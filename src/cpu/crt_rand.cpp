#include "cpu/crt_rand.hpp"
namespace sadx {
void crt_srand_6443b5(CrtRandState& s,std::uint32_t seed) noexcept{s.seed_at_2bcbdf8=seed;}
std::optional<std::uint32_t> crt_rand_6443bf(CrtRandState& s) noexcept{
    auto &seed=s.seed_at_2bcbdf8;
    if(!seed)return std::nullopt;
    const std::uint32_t next=*seed*0x343fdU+0x269ec3U;seed=next;return (next>>16)&0x7fffU;
}
std::uint32_t crt_rand_seed_6443bf(std::uint32_t &seed) noexcept{
    CrtRandState state{seed};
    const auto value=crt_rand_6443bf(state);
    if(state.seed_at_2bcbdf8)seed=*state.seed_at_2bcbdf8;
    return value.value_or(0);
}
} // namespace sadx
