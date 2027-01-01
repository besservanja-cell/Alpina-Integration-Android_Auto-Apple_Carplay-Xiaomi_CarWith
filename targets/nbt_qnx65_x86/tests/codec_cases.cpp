// Host-only differential test driver. Each record is a kind, size, then octets.
#include "alpina/carlife_pb.hpp"
#include <iostream>

namespace {
using namespace alpina;
using namespace alpina::carlife_pb;
typedef carwith::WireError Error;
typedef std::vector<uint8_t> Bytes;

int decode(unsigned kind, const Bytes& data, Bytes& result) {
    if (kind >= 1 && kind <= 6) {
        const carwith::CarLifeChannel::Value ch = static_cast<carwith::CarLifeChannel::Value>(kind);
        carwith::ChannelDecoder decoder(ch);
        Error::Value err = decoder.push(data.empty() ? NULL : &data[0], data.size());
        if (err != Error::None) return err;
        carwith::WireFrame frame;
        bool got = false;
        err = decoder.next_frame(got, frame);
        if (err != Error::None) return err;
        if (!got) return 6; // Incomplete TCP record, still waiting.
        if (carwith::is_media_channel(ch))
            return carwith::encode_media(frame.msg_type, frame.timestamp_ms, frame.payload, result);
        return carwith::encode_ctrl(frame.msg_type, frame.payload, result);
    }
    if (kind == 15) {
        carwith::IccoaDecoder decoder;
        Error::Value err = decoder.push(data.empty() ? NULL : &data[0], data.size());
        if (err != Error::None) return err;
        carwith::IccoaFrame frame;
        bool got = false;
        err = decoder.next_frame(got, frame);
        if (err != Error::None) return err;
        if (!got) return 6;
        return carwith::encode_iccoa_frame(frame.msg_type, frame.flags, frame.payload, result);
    }
    Error::Value err = Error::InvalidHeader;
    if (kind == 7) {
        ProtocolVersion version;
        err = pb_decode_protocol_version(data, version);
        if (!err) pb_encode_protocol_version(version, result);
    } else if (kind == 8) {
        VideoFormat video;
        err = pb_decode_video_format(data, video);
        if (!err) pb_encode_video_format(video, result);
    } else if (kind == 9) {
        DeviceInfo device;
        err = pb_decode_device_info(data, device);
        if (!err) pb_encode_device_info(device, result);
    } else if (kind == 10) {
        bool match = false;
        err = pb_version_matched(data, match);
        if (!err) result.push_back(match ? 1 : 2);
    } else if (kind == 11) {
        carwith::TouchPoint point;
        err = pb_decode_touch_point(data, point);
        if (!err) pb_encode_touch_point(point, result);
    } else if (kind == 12) {
        uint32_t key = 0;
        err = pb_decode_hard_key(data, key);
        if (!err) pb_encode_hard_key(key, result);
    } else if (kind == 13) {
        uint32_t rate = 0;
        uint8_t channels = 0;
        err = pb_decode_audio_format(data, rate, channels);
        if (!err) {
            pb_encode_varint(result, rate);
            result.push_back(channels);
        }
    } else if (kind == 14) {
        std::vector<FeatureInt> entries;
        err = pb_decode_feature_map(data, entries);
        if (!err) {
            result.push_back(static_cast<uint8_t>(entries.size()));
            for (size_t i = 0; i < entries.size(); ++i)
                if (entries[i].key == "DISABLE_RESOLUTION_OPTION") pb_encode_varint(result, entries[i].value);
        }
    }
    return err;
}
} // namespace

int main() {
    unsigned kind, size;
    while (std::cin >> kind >> size) {
        if (!kind || kind > 15 || size > 65535) return 2;
        Bytes data(size), out;
        for (unsigned i = 0; i < size; ++i) {
            unsigned b;
            if (!(std::cin >> b) || b > 255) return 2;
            data[i] = static_cast<uint8_t>(b);
        }
        std::cout << decode(kind, data, out);
        for (size_t i = 0; i < out.size(); ++i) std::cout << ' ' << static_cast<unsigned>(out[i]);
        std::cout << '\n';
    }
    return std::cin.eof() && std::cout.good() ? 0 : 2;
}
