/* EU context callbacks; preserve native call and return contracts. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
/* For these source-coordinate requests r2 holds the shifted raw byte,
 * rather than the extracted zone. Keep the extra fifth argument zero. */
template<uint32_t Code, uint32_t Mode>
void requestCoordinateCode(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source << 26);
    x.callLocal(0xC14B4, source & 1u, sourceZoneIndex(source), Code, Mode, 0, x.arg(5), x.arg(6), x.arg(7));
    x.ret(1);
}
template<uint32_t Fn, bool KeepContext, uint32_t Return>
void requestCoordinate(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x), side = source & 1u, zone = sourceZoneIndex(source);
    x.ret(source << 26);
    if constexpr (KeepContext)
        contextCall(x, Fn, x.arg(0), side, zone, x.arg(3));
    else
        contextCall(x, Fn, side, zone, x.arg(2), x.arg(3));
    x.ret(Return);
}
void requestPackedCoordinate(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x), coordinate=(source & 1u)|((sourceZoneIndex(source))<<8);
    x.ret(coordinate);
    contextCall(x, 0x2DF0C, source & 1u, coordinate, 1, x.arg(3));
    x.ret(1);
}
void requestSerial12A1(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t packed = x.at<uint16_t>(x.arg(0)+4), side = owner(x);
    x.ret(packed << 17);
    contextCall(x, 0xC17DC, side, 11, 0x12A1, serialFromFlags(packed));
    x.ret(1);
}
void requestSerialMode1(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t packed = x.at<uint16_t>(x.arg(0)+4), side = owner(x);
    x.ret(packed << 17);
    contextCall(x, 0xC310C, side, serialFromFlags(packed), 1, x.arg(3));
    x.ret(0);
}
void walkHandEffects(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x), context = x.arg(0);
    x.ret(source);
    contextCall(x, 0xDB2D4, source & 1u, 11, x.addr(0x8C9BC), context);
    x.ret(0);
}
SwapReg reg_RequestSourceCodeFB6Mode2({"libduel_eng.RequestSourceCodeFB6Mode2", MODULE, 0x5C4A0,
    requestCoordinateCode<0xFB6, 2>});
SwapReg reg_RequestSourceCode1119Mode3({"libduel_eng.RequestSourceCode1119Mode3", MODULE, 0x5C8D8,
    requestCoordinateCode<0x1119, 3>});
SwapReg reg_RequestSourceCode152AMode1({"libduel_eng.RequestSourceCode152AMode1", MODULE, 0x5F27C,
    requestCoordinateCode<0x152A, 1>});
SwapReg reg_RequestSourceCoordinateCA7A4({"libduel_eng.RequestSourceCoordinateCA7A4", MODULE, 0x5DB80,
    requestCoordinate<0xCA7A4, false, 1>});
SwapReg reg_RequestContextCoordinateCA9D0({"libduel_eng.RequestContextCoordinateCA9D0", MODULE, 0x614C4,
    requestCoordinate<0xCA9D0, true, 1>});
SwapReg reg_RequestContextCoordinateC2A10({"libduel_eng.RequestContextCoordinateC2A10", MODULE, 0x8EFD0,
    requestCoordinate<0xC2A10, true, 0>});
SwapReg reg_RequestOwnerPackedCoordinateMode1({"libduel_eng.RequestOwnerPackedCoordinateMode1", MODULE, 0x5C754,
    requestPackedCoordinate});
SwapReg reg_RequestOwnerSerial12A1({"libduel_eng.RequestOwnerSerial12A1", MODULE, 0x5D900,
    requestSerial12A1});
SwapReg reg_RequestOwnerSerialMode1({"libduel_eng.RequestOwnerSerialMode1", MODULE, 0x7B714,
    requestSerialMode1});
SwapReg reg_WalkHandEffectsWithContext8C9BC({"libduel_eng.WalkHandEffectsWithContext8C9BC", MODULE, 0x8CA0C,
    walkHandEffects});
} // namespace
