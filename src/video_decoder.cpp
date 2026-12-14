/*
    aglea
    Copyright (C) 2026  miyabi-no1-fan

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
#include "video_decoder.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <new>
#include <optional>
#include <span>
#include <spanstream>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavcodec/packet.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/frame.h>
#include <libavutil/log.h>
#include <libavutil/mathematics.h>
#include <libavutil/pixfmt.h>
#include <libswscale/swscale.h>
}

namespace aglea {

std::optional<VideoDecoder> VideoDecoder::open_file(const char* path, AVPixelFormat out_format) {
    VideoDecoder vd;
    if (!vd.create_ictx(path) || !vd.create_decoder() || !vd.create_sws(out_format)) {
        return std::nullopt;
    }
    vd.discard_unused_streams();
    #ifdef NDEBUG
    av_log_set_level(AV_LOG_ERROR);
    #endif
    return vd;
}

std::optional<VideoDecoder> VideoDecoder::open_file(std::span<const char> buf,
                                                    AVPixelFormat out_format) {
    VideoDecoder vd;
    if (!vd.create_ictx(buf) || !vd.create_decoder() || !vd.create_sws(out_format)) {
        return std::nullopt;
    }
    vd.discard_unused_streams();
    #ifdef NDEBUG
    av_log_set_level(AV_LOG_ERROR);
    #endif
    return vd;
}

bool VideoDecoder::create_ictx(const char* path) {
    AVFormatContext* raw = nullptr;
    if (avformat_open_input(&raw, path, nullptr, nullptr) < 0) return false;
    ictx = FormatContext(raw);
    if (avformat_find_stream_info(ictx.get(), nullptr) < 0) return false;
    return true;
}

bool VideoDecoder::create_ictx(std::span<const char> buf) {
    auto read = [](void* p, std::uint8_t* out, int n) -> int {
        auto& is = *static_cast<std::ispanstream*>(p);
        is.read(reinterpret_cast<char*>(out), n);
        return is.gcount() > 0 ? static_cast<int>(is.gcount()) : AVERROR_EOF;
    };

    auto seek = [](void* p, std::int64_t off, int whence) -> std::int64_t {
        auto& is = *static_cast<std::ispanstream*>(p);
        is.clear();  // a read that hit EOF leaves failbit set
        switch (whence & ~AVSEEK_FORCE) {
            case AVSEEK_SIZE: return std::ssize(is.span());
            case SEEK_SET: is.seekg(off, std::ios::beg); break;
            case SEEK_CUR: is.seekg(off, std::ios::cur); break;
            case SEEK_END: is.seekg(off, std::ios::end); break;
            default: return AVERROR(EINVAL);
        }
        return is ? static_cast<std::int64_t>(is.tellg()) : AVERROR(EINVAL);
    };

    static constexpr std::size_t BUFFER_SIZE = 32768;

    auto* io_buf = static_cast<std::uint8_t*>(av_malloc(BUFFER_SIZE));
    auto* stream = new std::ispanstream(buf);
    AVIOContext* io = nullptr;
    if (io_buf && stream) {
        io = avio_alloc_context(io_buf, BUFFER_SIZE, 0, stream, read, nullptr, seek);
    }
    if (!io) {
        delete stream;
        return false;
    }
    avio.reset(io);

    AVFormatContext* raw = avformat_alloc_context();
    if (!raw) return false;
    raw->pb = avio.get();
    raw->flags |= AVFMT_FLAG_CUSTOM_IO;
    if (avformat_open_input(&raw, nullptr, nullptr, nullptr) < 0) return false;
    ictx.reset(raw);
    if (avformat_find_stream_info(ictx.get(), nullptr) < 0) return false;
    return true;
}

bool VideoDecoder::create_decoder() {
    const AVCodec* codec = nullptr;
    video_stream = av_find_best_stream(ictx.get(), AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
    if (video_stream < 0 || codec == nullptr) return false;
    decoder = CodecContext(avcodec_alloc_context3(codec));
    if (!decoder) return false;
    avcodec_parameters_to_context(decoder.get(), ictx->streams[video_stream]->codecpar);
    if (avcodec_open2(decoder.get(), codec, nullptr) < 0) return false;
    return true;
}

bool VideoDecoder::create_sws(AVPixelFormat out_format) {
    sws = SwsContext(sws_getContext(decoder->width, decoder->height, decoder->pix_fmt,
                                    decoder->width, decoder->height, out_format, SWS_BILINEAR,
                                    nullptr, nullptr, nullptr));
    if (!sws) return false;
    return true;
}

void VideoDecoder::seek(std::int64_t target_us) {
    avformat_seek_file(ictx.get(), -1, INT64_MIN, target_us + start_time_us(), INT64_MAX, 0);
    avcodec_flush_buffers(decoder.get());
}

std::int64_t VideoDecoder::start_time_us() const {
    if (ictx->streams[video_stream]->start_time != AV_NOPTS_VALUE) {
        return av_rescale_q(ictx->streams[video_stream]->start_time,
                            ictx->streams[video_stream]->time_base, AV_TIME_BASE_Q);
    } else if (ictx->start_time != AV_NOPTS_VALUE) {
        return ictx->start_time;
    } else {
        return 0;
    }
}

void VideoDecoder::discard_unused_streams() {
    for (unsigned i = 0; i < ictx->nb_streams; i++) {
        AVStream* strm = ictx->streams[i];
        if (strm->codecpar->codec_type != AVMEDIA_TYPE_VIDEO) {
            strm->discard = AVDISCARD_ALL;
        }
    }
}

std::expected<VideoDecoder::Frame, VideoDecoder::Error> VideoDecoder::next_frame() {
    Frame decoded(av_frame_alloc());
    Packet packet(av_packet_alloc());
    if (!decoded || !packet) throw std::bad_alloc();

    while (true) {
        int ret = avcodec_receive_frame(decoder.get(), decoded.get());
        if (ret >= 0) {
            Frame scaled(av_frame_alloc());
            if (!scaled) throw std::bad_alloc();
            if (sws_scale_frame(sws.get(), scaled.get(), decoded.get()) < 0)
                return std::unexpected(Error::Sws);
            av_frame_copy_props(scaled.get(), decoded.get());
            scaled->pts = scaled->best_effort_timestamp;
            if (scaled->pts == AV_NOPTS_VALUE) {
                scaled->pts = 0;
            } else {
                scaled->pts = av_rescale_q(scaled->pts, ictx->streams[video_stream]->time_base,
                                           AV_TIME_BASE_Q);
                scaled->pts = scaled->pts - start_time_us();
            }
            scaled->time_base = AV_TIME_BASE_Q;
            return scaled;
        }

        if (ret == AVERROR_EOF) {
            return std::unexpected(Error::Eof);
        }

        if (ret != AVERROR(EAGAIN)) {
            return std::unexpected(Error::Decode);
        }

        ret = av_read_frame(ictx.get(), packet.get());
        if (ret < 0) {
            avcodec_send_packet(decoder.get(), nullptr);
        } else {
            if (packet->stream_index == video_stream)
                avcodec_send_packet(decoder.get(), packet.get());
            av_packet_unref(packet.get());
        }
    }
}

}  // namespace aglea