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
#pragma once
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <spanstream>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavcodec/packet.h>
#include <libavformat/avformat.h>
#include <libavformat/avio.h>
#include <libavutil/frame.h>
#include <libavutil/pixfmt.h>
#include <libswscale/swscale.h>
}

namespace aglea {

class VideoDecoder {
    struct AVFormatContextDeleter {
        void operator()(AVFormatContext* ictx) const { avformat_close_input(&ictx); }
    };
    using FormatContext = std::unique_ptr<AVFormatContext, AVFormatContextDeleter>;

    struct AVCodecContextDeleter {
        void operator()(AVCodecContext* decoder) const { avcodec_free_context(&decoder); }
    };
    using CodecContext = std::unique_ptr<AVCodecContext, AVCodecContextDeleter>;

    struct SwsContextDeleter {
        void operator()(::SwsContext* sws) const { sws_freeContext(sws); }
    };
    using SwsContext = std::unique_ptr<::SwsContext, SwsContextDeleter>;

    struct AVPacketDeleter {
        void operator()(AVPacket* pkt) const { av_packet_free(&pkt); }
    };
    using Packet = std::unique_ptr<AVPacket, AVPacketDeleter>;

    struct AVIOContextDeleter {
        void operator()(AVIOContext* io) const {
            delete static_cast<std::ispanstream*>(io->opaque);
            av_freep(&io->buffer);
            avio_context_free(&io);
        }
    };
    using IOContext = std::unique_ptr<AVIOContext, AVIOContextDeleter>;

    IOContext avio;
    FormatContext ictx;
    CodecContext decoder;
    SwsContext sws;
    int video_stream = -1;

   public:
    struct AVFrameDeleter {
        void operator()(AVFrame* f) const { av_frame_free(&f); }
    };
    using Frame = std::unique_ptr<AVFrame, AVFrameDeleter>;

    VideoDecoder() = default;
    VideoDecoder(const VideoDecoder&) = delete;
    VideoDecoder& operator=(const VideoDecoder&) = delete;
    VideoDecoder(VideoDecoder&&) noexcept = default;
    VideoDecoder& operator=(VideoDecoder&&) noexcept = default;

    static std::optional<VideoDecoder> open_file(const char* path, AVPixelFormat out_format);
    static std::optional<VideoDecoder> open_file(std::span<const char> buf,
                                                 AVPixelFormat out_format);

    enum class Error {
        // decoding error
        Decode,
        // software scaling error
        Sws,
        // hit the end of file
        Eof,
    };

    // on success, frame is non-null
    std::expected<Frame, Error> next_frame();

    void seek(std::int64_t target_us);

   private:
    bool create_ictx(const char* path);
    bool create_ictx(std::span<const char> buf);
    bool create_decoder();
    bool create_sws(AVPixelFormat out_format);
    void discard_unused_streams();
    std::int64_t start_time_us() const;
};

}  // namespace aglea
