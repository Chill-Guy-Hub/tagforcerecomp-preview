/* EU native callback contracts; preserve original helper boundaries. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void queryIndexedDescriptor(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t index = x.at<uint16_t>(x.arg(0)+20)&511u;
    const uint32_t descriptor = x.at<uint16_t>(x.addr(0x110458)+4u*index);
    x.ret(descriptor);
    x.ret(static_cast<int32_t>(contextCall(x, 0xFC120, descriptor&0x1FFFu, x.arg(1), x.arg(2), x.arg(3)))>=1200);
}
void initializeStateSeven(SwapCtx &x) {
    x.at<uint32_t>(x.addr(0x111CC0))=7; x.at<uint32_t>(x.addr(0x111CF0))=x.arg(0);
    x.at<uint32_t>(x.addr(0x111CCC))=0; x.at<uint32_t>(x.addr(0x111CC8))=0;
    x.at<uint32_t>(x.addr(0x111CD8))=x.at<uint32_t>(x.addr(0x10C084));
}
void queryTwoOutputWords(SwapCtx &x) {
    GuestStack frame(x, 32);
    const uint32_t output = x.c->r[29]+24;
    contextCall(x, 0x786FC, x.arg(0), output, x.arg(2), x.arg(3));
    x.ret(x.at<uint32_t>(output)!=0||x.at<uint32_t>(output+4)!=0);
}
void compareBattleSides(SwapCtx &x) {
    const uint32_t first = x.at<uint32_t>(x.addr(0x10C5A0));
    x.ret(first!=owner(x)&&first!=x.at<uint32_t>(x.addr(0x10C5A4)));
}
void compareRecordDifference(SwapCtx &x) {
    const uint32_t first = x.at<uint32_t>(x.addr(0x10E4EC)), second = x.at<uint32_t>(x.addr(0x10F498));
    x.ret(static_cast<int32_t>(first-second)>=8000||static_cast<int32_t>(second-first)>=8000);
}
void toggleHalfwordForClearBit2(SwapCtx &x) {
    if (!(x.at<uint8_t>(x.arg(0)+4)&4u)) {auto &value = x.at<uint16_t>(x.arg(1)+8);value = uint16_t(!value);}
    x.ret(0);
}
void queryOtherContextHandMask(SwapCtx &x) {
    const uint32_t context = x.at<uint32_t>(x.addr(0x10CE6C));
    x.ret(x.arg(0)!=(x.at<uint8_t>(context+2)&1u)&&x.arg(1)==11?0x800:0);
}
void requestBattleWhenClear(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (x.at<uint32_t>(x.addr(0x10C5B4))==0){
        x.ret((x.addr(0x10C5C0)+0x8000u)&0xFFFF0000u);
        contextCall(x, 0xCA170, x.arg(0), x.at<uint32_t>(x.addr(0x10C5A4)), x.at<uint32_t>(x.addr(0x10C5C0)), x.arg(3));
    }
    x.ret(0);
}
/* The native loop consumes a caller-owned count and ends with all ones. */
void consumeCountAndRewind(SwapCtx &x) {
    auto &count = x.at<uint32_t>(x.arg(0)+20);
    const uint32_t pointer = x.arg(1)-24u*count;
    count = 0xFFFFFFFFu;
    x.ret(count); x.ret(contextCall(x, 0x9C394, x.arg(0), pointer, x.arg(2), x.arg(3)));
}
void findTableId(SwapCtx &x) {
    constexpr uint32_t kTable = 0x10ACB4, kEntries = 94, kStride = 8;
    const uint32_t requestedId = x.arg(0);
    for (uint32_t index = 0; index < kEntries; ++index) {
        const uint32_t address = x.addr(kTable + index * kStride);
        if (x.at<uint16_t>(address) == requestedId) {
            x.ret(address);
            return;
        }
    }
    x.ret(0);
}
SwapReg reg_IsIndexedDescriptorQueryAtLeast1200({"libduel_eng.IsIndexedDescriptorQueryAtLeast1200", MODULE, 0xD2D0,
    queryIndexedDescriptor});
SwapReg reg_InitializeNativeStateSeven({"libduel_eng.InitializeNativeStateSeven", MODULE, 0x30EFC,
    initializeStateSeven});
SwapReg reg_HasEitherNativeOutputWord({"libduel_eng.HasEitherNativeOutputWord", MODULE, 0x67A8C,
    queryTwoOutputWords});
SwapReg reg_IsBattleSideDifferentFromOwnerAndOther({"libduel_eng.IsBattleSideDifferentFromOwnerAndOther", MODULE, 0x75870,
    compareBattleSides});
SwapReg reg_IsPlayerWordDifferenceAtLeast8000({"libduel_eng.IsPlayerWordDifferenceAtLeast8000", MODULE, 0x77380,
    compareRecordDifference});
SwapReg reg_ToggleContextHalfword8ForClearBit2({"libduel_eng.ToggleContextHalfword8ForClearBit2", MODULE, 0x7FC70,
    toggleHalfwordForClearBit2});
SwapReg reg_QueryOtherContextHandMask({"libduel_eng.QueryOtherContextHandMask", MODULE, 0x80648,
    queryOtherContextHandMask});
SwapReg reg_RequestBattleCoordinateWhenClear({"libduel_eng.RequestBattleCoordinateWhenClear", MODULE, 0x8EF2C,
    requestBattleWhenClear});
SwapReg reg_ConsumeCountAndRewindContextPointer({"libduel_eng.ConsumeCountAndRewindContextPointer", MODULE, 0x98890,
    consumeCountAndRewind});
SwapReg reg_FindIdInNativeTable94({"libduel_eng.FindIdInNativeTable94", MODULE, 0xA0454,
    findTableId});
} // namespace
