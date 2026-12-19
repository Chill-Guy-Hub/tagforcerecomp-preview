/* EU callback contracts; see docs/tf1effects/CALLBACK_QUERY_BATCH.md. */
#include "callback_query_helpers.h"

namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void oppositeHandEffect(SwapCtx &x) {
    const uint32_t opposite = 1u-owner(x);
    x.ret(1);
    x.ret(contextCall(x, 0xDADC0, opposite, 11, 4769, x.arg(3)));
}
void forwardOwner5539(SwapCtx &x) {
    const uint32_t source = sourceByte(x);
    x.ret(source);
    x.ret(contextCall(x, 0x6EF0, source & 1u, 5539, x.arg(2), x.arg(3)));
}
void forwardOwnerId(SwapCtx &x) {
    const uint32_t source = sourceByte(x), id = x.at<uint16_t>(x.arg(0));
    x.ret(source);
    x.ret(contextCall(x, 0xDFD08, source & 1u, id, x.arg(2), x.arg(3)));
}
/* Both entries select mode 7 if the final flag is nonzero, else Boolean
 * of the first flag. The last flag is not passed as a normalized value. */
uint32_t chooseMode(uint32_t flag, uint32_t forceModeSeven) {
    if (forceModeSeven != 0)
        return 7;
    return flag != 0 ? 1u : 0u;
}

void forward2DD88Mode(SwapCtx &x) {
    const uint32_t mode = chooseMode(x.arg(2), x.arg(3));
    x.ret(mode);
    x.ret(contextCall(x, 0x2DD88, x.arg(0), x.arg(1), mode, x.arg(3)));
}
void forward2DC04Mode8(SwapCtx &x) {
    x.ret(contextCall(x, 0x2DC04, x.arg(0), 8, x.arg(1), uint16_t(x.arg(2))));
}
void forwardHost49Mode7(SwapCtx &x) {
    const uint32_t upper = x.arg(2) << 16;
    const uint32_t packed = upper | (x.arg(1) & 0xFFFFu);
    x.ret(upper);
    x.ret(contextCall(x, 0xF7588, 49, 7, x.arg(0), packed));
}
void insertContextZeroMode(SwapCtx &x) {
    x.ret(contextCall(x, context_fn::Insert, 0, x.arg(0), x.arg(1), 0));
}
void forward67424Mode(SwapCtx &x) {
    const uint32_t mode = chooseMode(x.arg(3), x.arg(4));
    x.ret(mode);
    x.ret(contextCall(x, 0x67424, x.arg(0), x.arg(1), x.arg(2), mode));
}
void ownerHandEffect(SwapCtx &x) {
    const uint32_t source = sourceByte(x);
    x.ret(source);
    x.ret(contextCall(x, 0xDAFF0, source & 1u, 11, 5312, x.arg(3)));
}
void contextZoneId(SwapCtx &x) {
    const uint32_t source = sourceByte(x), id = x.at<uint16_t>(x.arg(0));
    x.ret(source << 26);
    x.ret(contextCall(x, 0xDAFF0, source & 1u, sourceZoneIndex(source), id, x.arg(3)));
}

SwapReg reg_CountOppositeHandEffect4769({"libduel_eng.CountOppositeHandEffect4769", MODULE, 0x1A088,
    oppositeHandEffect});
SwapReg reg_ForwardOwnerCriterion5539({"libduel_eng.ForwardOwnerCriterion5539", MODULE, 0x1A0CC,
    forwardOwner5539});
SwapReg reg_ForwardOwnerAndContextId({"libduel_eng.ForwardOwnerAndContextId", MODULE, 0x1B06C,
    forwardOwnerId});
SwapReg reg_Forward2DD88Mode({"libduel_eng.Forward2DD88Mode", MODULE, 0x2DD64,
    forward2DD88Mode});
SwapReg reg_Forward2DC04Mode8({"libduel_eng.Forward2DC04Mode8", MODULE, 0x2DF0C,
    forward2DC04Mode8});
SwapReg reg_ForwardHost49Mode7Packed({"libduel_eng.ForwardHost49Mode7Packed", MODULE, 0x45AD8,
    forwardHost49Mode7});
SwapReg reg_InsertContextWithZeroMode({"libduel_eng.InsertContextWithZeroMode", MODULE, 0x4A418,
    insertContextZeroMode});
SwapReg reg_Forward67424Mode({"libduel_eng.Forward67424Mode", MODULE, 0x675CC,
    forward67424Mode});
SwapReg reg_QueryOwnerHandEffect5312({"libduel_eng.QueryOwnerHandEffect5312", MODULE, 0x6D13C,
    ownerHandEffect});
SwapReg reg_QueryContextZoneAndId({"libduel_eng.QueryContextZoneAndId", MODULE, 0x7756C,
    contextZoneId});
} // namespace
