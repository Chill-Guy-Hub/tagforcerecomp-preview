/* EU native callback contracts; preserve original helper boundaries. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void classifyFixedId(SwapCtx &x) {
    switch (x.arg(0)) {
    case 0x1A65:
    case 0x19A5: x.ret(3); break;
    case 0x17C6: x.ret(2); break;
    default: x.ret(1); break;
    }
}
void forward235F4(SwapCtx &x) {x.ret(contextCall(x, 0x235F4, x.arg(0), x.arg(1), 1, 0));}
void forwardPackedFlags(SwapCtx &x) {
    const uint32_t flags = 0x30u|(x.arg(2)?1u:0u)|(x.arg(3)?8u:0u);
    x.ret(flags);
    x.ret(contextCall(x, 0x2DC04, x.arg(0), 2, uint16_t(x.arg(1)), flags));
}
void requestHost49(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = x.arg(0), value = x.arg(1);
    if (x.at<uint32_t>(x.addr(0x10C088)+4u*side)==0) x.ret(contextCall(x, 0xF7588, 49, 0, value, 0));
}
/* The original post-call ID is fixed, not a restoration of the incoming ID. */
template<uint32_t Fn, bool Previous>
void replaceContextId(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    const uint32_t id = x.at<uint16_t>(Previous?context-24:x.arg(1));
    x.at<uint16_t>(context)=uint16_t(id);
    x.ret(id);
    contextCall(x, Fn, context, x.arg(1), x.arg(2), x.arg(3));
    x.at<uint16_t>(context)=0x183E;
}
template<uint32_t Fn, bool FixedTwo = false>
void queryThenAction(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    const uint32_t value = contextCall(x, 0x4901C, context, x.arg(1), x.arg(2), x.arg(3));
    contextCall(x, Fn, context, value, FixedTwo?2:x.arg(2), x.arg(3));
    x.ret(0);
}
SwapReg reg_ClassifyThreeFixedIds({"libduel_eng.ClassifyThreeFixedIds", MODULE, 0x21F44,
    classifyFixedId});
SwapReg reg_Forward235F4ModeOne({"libduel_eng.Forward235F4ModeOne", MODULE, 0x235E8,
    forward235F4});
SwapReg reg_Forward2DC04PackedFlags({"libduel_eng.Forward2DC04PackedFlags", MODULE, 0x2DDDC,
    forwardPackedFlags});
SwapReg reg_RequestHost49ForZeroSideMode({"libduel_eng.RequestHost49ForZeroSideMode", MODULE, 0x4589C,
    requestHost49});
SwapReg reg_ResolvePreviousContextIdThen183E({"libduel_eng.ResolvePreviousContextIdThen183E", MODULE, 0x592B0,
    replaceContextId<0x48F1C, true>});
SwapReg reg_RequestDestructionFromQuery4901C({"libduel_eng.RequestDestructionFromQuery4901C", MODULE, 0x7837C,
    queryThenAction<0xCA0C0>});
SwapReg reg_RequestCA5FCFromQuery4901C({"libduel_eng.RequestCA5FCFromQuery4901C", MODULE, 0x81EB0,
    queryThenAction<0xCA5FC>});
SwapReg reg_RequestCA528ModeTwoFromQuery({"libduel_eng.RequestCA528ModeTwoFromQuery", MODULE, 0x8E630,
    queryThenAction<0xCA528, true>});
SwapReg reg_ResolveSecondContextIdThen183E({"libduel_eng.ResolveSecondContextIdThen183E", MODULE, 0x9BFD8,
    replaceContextId<0x49744, false>});
SwapReg reg_RequestCAA34FromQuery4901C({"libduel_eng.RequestCAA34FromQuery4901C", MODULE, 0xF4C8C,
    queryThenAction<0xCAA34>});
} // namespace
