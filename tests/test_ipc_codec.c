/* IPC payload codec: round-trips, exact-length rejection, and the track age
 * rewrite ttcd applies between IPC_TRACKS and TM_TRACKS. */

#include "test_util.h"
#include "gama_ipc.h"
#include "gama_frame.h"
#include "gama_tm.h"

int main(void)
{
    uint8_t buf[GAMA_FRAME_MAX_PAYLOAD];

    TEST_GROUP("ipc: hello round-trip");
    {
        gama_ipc_hello_t in = { .role = GAMA_IPC_ROLE_OBC, .version = GAMA_IPC_VERSION }, out;
        CHECK_EQ_INT(gama_ipc_hello_encode(buf, sizeof(buf), &in), GAMA_IPC_HELLO_LEN);
        CHECK_EQ_INT(gama_ipc_hello_decode(buf, GAMA_IPC_HELLO_LEN, &out), GAMA_IPC_HELLO_LEN);
        CHECK_EQ_INT(out.role, GAMA_IPC_ROLE_OBC);
        CHECK_EQ_INT(out.version, GAMA_IPC_VERSION);
    }

    TEST_GROUP("ipc: time round-trip keeps full 32-bit ranges");
    {
        gama_ipc_time_t in = { .unix_s = 0xFEDCBA98u, .nsec = 999999999u }, out;
        CHECK_EQ_INT(gama_ipc_time_encode(buf, sizeof(buf), &in), GAMA_IPC_TIME_LEN);
        CHECK_EQ_INT(gama_ipc_time_decode(buf, GAMA_IPC_TIME_LEN, &out), GAMA_IPC_TIME_LEN);
        CHECK_EQ_INT(out.unix_s, 0xFEDCBA98u);
        CHECK_EQ_INT(out.nsec, 999999999u);
    }

    TEST_GROUP("ipc: telemetry round-trip, including negative values");
    {
        gama_ipc_telemetry_t in = {
            .battery_mv = 8123, .current_ma = -432, .temp_bat_ccel = -150,
            .temp_ext_ccel = 2345, .roll_cdeg = -17999, .pitch_cdeg = 4500,
            .yaw_cdeg = 32767, .flags = GAMA_IPC_TEL_F_HEATER_ON,
        }, out;
        CHECK_EQ_INT(gama_ipc_telemetry_encode(buf, sizeof(buf), &in), GAMA_IPC_TELEMETRY_LEN);
        CHECK_EQ_INT(gama_ipc_telemetry_decode(buf, GAMA_IPC_TELEMETRY_LEN, &out),
                     GAMA_IPC_TELEMETRY_LEN);
        /* Field by field: the struct has padding since the flags byte. */
        CHECK_EQ_INT(out.battery_mv, in.battery_mv);
        CHECK_EQ_INT(out.current_ma, in.current_ma);
        CHECK_EQ_INT(out.temp_bat_ccel, in.temp_bat_ccel);
        CHECK_EQ_INT(out.temp_ext_ccel, in.temp_ext_ccel);
        CHECK_EQ_INT(out.roll_cdeg, in.roll_cdeg);
        CHECK_EQ_INT(out.pitch_cdeg, in.pitch_cdeg);
        CHECK_EQ_INT(out.yaw_cdeg, in.yaw_cdeg);
        CHECK_EQ_INT(out.flags, GAMA_IPC_TEL_F_HEATER_ON);
    }

    TEST_GROUP("ipc: stat round-trip");
    {
        gama_ipc_stat_t in = { .msgs_received = 61234, .msgs_decoded = 60001,
                               .aircraft_tracked = 20, .dump1090_restarts = 3,
                               .flags = GAMA_IPC_STAT_F_DUMP1090_UP }, out;
        CHECK_EQ_INT(gama_ipc_stat_encode(buf, sizeof(buf), &in), GAMA_IPC_STAT_LEN);
        CHECK_EQ_INT(gama_ipc_stat_decode(buf, GAMA_IPC_STAT_LEN, &out), GAMA_IPC_STAT_LEN);
        /* Field by field: the struct has padding since the flags byte. */
        CHECK_EQ_INT(out.msgs_received,     in.msgs_received);
        CHECK_EQ_INT(out.msgs_decoded,      in.msgs_decoded);
        CHECK_EQ_INT(out.aircraft_tracked,  in.aircraft_tracked);
        CHECK_EQ_INT(out.dump1090_restarts, in.dump1090_restarts);
        CHECK_EQ_INT(out.flags,             in.flags);
    }

    TEST_GROUP("ipc: decoders require the exact length");
    {
        /* A payload of the wrong size is a protocol error between two of our
         * own processes. Parsing it leniently would hide the bug. */
        gama_ipc_hello_t h; gama_ipc_time_t t; gama_ipc_telemetry_t tm; gama_ipc_stat_t st;
        CHECK_EQ_INT(gama_ipc_hello_decode(buf, 1, &h), GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_hello_decode(buf, 3, &h), GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_time_decode(buf, 7, &t), GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_telemetry_decode(buf, 14, &tm), GAMA_FRAME_ERR_LEN);   /* v2 */
        CHECK_EQ_INT(gama_ipc_telemetry_decode(buf, 16, &tm), GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_stat_decode(buf, 12, &st), GAMA_FRAME_ERR_LEN);   /* v1 */
        CHECK_EQ_INT(gama_ipc_stat_decode(buf, 14, &st), GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_hello_decode(NULL, 2, &h), GAMA_FRAME_ERR_ARG);
        CHECK_EQ_INT(gama_ipc_hello_encode(buf, 1, &h), GAMA_FRAME_ERR_ARG);
    }

    TEST_GROUP("ipc: roster payload is one to 22 whole records");
    {
        CHECK_EQ_INT(gama_ipc_roster_count(0), GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_roster_count(11), 1);
        CHECK_EQ_INT(gama_ipc_roster_count(12), GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_roster_count(22 * 11), 22);
        CHECK_EQ_INT(gama_ipc_roster_count(23 * 11), GAMA_FRAME_ERR_LEN);
    }

    TEST_GROUP("ipc: tracks payload is a header and whole records");
    {
        gama_ipc_tracks_hdr_t h = { .epoch_ms = 0x01020304u, .index = 1, .count = 2 }, back;
        size_t n, len = GAMA_IPC_TRACKS_HEADER_LEN;
        CHECK_EQ_INT(gama_ipc_tracks_header_encode(buf, sizeof(buf), &h), 6);
        CHECK_EQ_INT(buf[0], 0x04);   /* epoch little-endian, then index, count */
        CHECK_EQ_INT(buf[4], 1);
        CHECK_EQ_INT(buf[5], 2);

        CHECK_EQ_INT(gama_ipc_tracks_decode(buf, len, &back, &n), 6);
        CHECK_EQ_INT(back.epoch_ms, 0x01020304u);
        CHECK_EQ_INT(back.index, 1);
        CHECK_EQ_INT(back.count, 2);
        CHECK_EQ_INT(n, 0);

        CHECK_EQ_INT(gama_ipc_tracks_decode(buf, len + 3 * GAMA_TRACK_WIRE_LEN, &back, &n), 6);
        CHECK_EQ_INT(n, 3);

        /* The maximum: twelve records, 246 bytes, still one frame. */
        CHECK_EQ_INT(gama_ipc_tracks_decode(buf, len + 12 * GAMA_TRACK_WIRE_LEN, &back, &n), 6);
        CHECK_EQ_INT(n, 12);
        CHECK(len + 12 * GAMA_TRACK_WIRE_LEN <= GAMA_FRAME_MAX_PAYLOAD);

        CHECK_EQ_INT(gama_ipc_tracks_decode(buf, len + 13 * GAMA_TRACK_WIRE_LEN, &back, &n),
                     GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_tracks_decode(buf, len + GAMA_TRACK_WIRE_LEN + 1, &back, &n),
                     GAMA_FRAME_ERR_LEN);
        CHECK_EQ_INT(gama_ipc_tracks_decode(buf, 5, &back, &n), GAMA_FRAME_ERR_SHORT);
    }

    TEST_GROUP("ipc: tracks index and count must be consistent");
    {
        gama_ipc_tracks_hdr_t h = { .epoch_ms = 1, .index = 2, .count = 2 }, back;
        size_t n;
        CHECK_EQ_INT(gama_ipc_tracks_header_encode(buf, sizeof(buf), &h), GAMA_FRAME_ERR_ARG);
        h.index = 0; h.count = 0;
        CHECK_EQ_INT(gama_ipc_tracks_header_encode(buf, sizeof(buf), &h), GAMA_FRAME_ERR_ARG);
        h.count = GAMA_IPC_TRACKS_MAX_FRAMES + 1;
        CHECK_EQ_INT(gama_ipc_tracks_header_encode(buf, sizeof(buf), &h), GAMA_FRAME_ERR_ARG);

        /* The same checks on the receiving side, against hand-built bytes. */
        uint8_t raw[6] = { 0, 0, 0, 0, 3, 3 };          /* index 3 of 3 */
        CHECK_EQ_INT(gama_ipc_tracks_decode(raw, 6, &back, &n), GAMA_FRAME_ERR_LEN);
        raw[4] = 0; raw[5] = 0;                          /* count 0 */
        CHECK_EQ_INT(gama_ipc_tracks_decode(raw, 6, &back, &n), GAMA_FRAME_ERR_LEN);
    }

    TEST_GROUP("track age: rewritten in place, other fields untouched");
    {
        gama_track_t t = { .icao = 0xABCDEFu, .latitude = 10.0, .longitude = -20.0,
                           .altitude_ft = 30000, .ground_speed_kt = 420.0,
                           .track_deg = 45.0, .vertical_rate_fpm = 64,
                           .age_ds = 12, .flags = GAMA_TRACK_F_POSITION };
        uint8_t rec[GAMA_TRACK_WIRE_LEN], before[GAMA_TRACK_WIRE_LEN];
        gama_track_encode(rec, sizeof(rec), &t);
        memcpy(before, rec, sizeof(rec));

        CHECK_EQ_INT(gama_track_age_add(rec, 30), 42);

        gama_track_t back;
        gama_track_decode(rec, sizeof(rec), &back);
        CHECK_EQ_INT(back.age_ds, 42);
        /* Every byte except the two age bytes is unchanged. */
        CHECK_MEM_EQ(rec, before, 17);
        CHECK_EQ_INT(rec[19], before[19]);
    }

    TEST_GROUP("track age: saturates instead of wrapping");
    {
        /* A wrapped age would make a stale aircraft look freshly updated. */
        gama_track_t t = { .age_ds = 65000 };
        uint8_t rec[GAMA_TRACK_WIRE_LEN];
        gama_track_encode(rec, sizeof(rec), &t);
        CHECK_EQ_INT(gama_track_age_add(rec, 1000), 65535);
        CHECK_EQ_INT(gama_track_age_add(rec, 0xFFFFFFFFu), 65535);

        t.age_ds = 0;
        gama_track_encode(rec, sizeof(rec), &t);
        CHECK_EQ_INT(gama_track_age_add(rec, 0), 0);
    }

    TEST_GROUP("ipc: every role has a name");
    {
        CHECK_STR_EQ(gama_ipc_role_name(GAMA_IPC_ROLE_ADSBD), "adsbd");
        CHECK_STR_EQ(gama_ipc_role_name(GAMA_IPC_ROLE_OBC), "obc");
        CHECK_STR_EQ(gama_ipc_role_name(GAMA_IPC_ROLE_TOOL), "tool");
        CHECK_STR_EQ(gama_ipc_role_name(99), "none");
    }

    TEST_SUMMARY("test_ipc_codec");
}
