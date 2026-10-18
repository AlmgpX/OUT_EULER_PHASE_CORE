// Read-only experiment diagnostics. Production store/retrieve code is unchanged.
#pragma once
#include "out/associative_memory.hpp"
#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <type_traits>

namespace out::associative {
struct MemoryAudit {
    struct State {
        std::uint64_t digest=0, padding_digest=0;
        std::size_t payload=0, retained=0, cursor=0, nonzero_padding=0;
        Summary summary{};
    };
    static constexpr auto meaningful_bytes(){
        static_assert(std::is_standard_layout_v<Fact> && std::is_trivially_copyable_v<Fact>);
        std::array<bool,sizeof(Fact)> mask{};
        auto mark=[&](std::size_t at,std::size_t n){for(std::size_t i=0;i<n;++i)mask[at+i]=true;};
        mark(offsetof(Fact,value),sizeof(Fact::value));mark(offsetof(Fact,root),sizeof(Fact::root));
        mark(offsetof(Fact,tick),sizeof(Fact::tick));mark(offsetof(Fact,weight),sizeof(Fact::weight));
        return mask;
    }
    static std::uint64_t bytes_digest(std::span<const std::uint8_t> data,bool normalize){
        constexpr auto mask=meaningful_bytes();std::uint64_t h=1469598103934665603ull;
        for(std::size_t i=0;i<data.size();++i){const auto b=normalize&&!mask[i%sizeof(Fact)]?0:data[i];h=(h^b)*1099511628211ull;}return h;
    }
    static State inspect(const Memory& m)noexcept{
        State s;s.payload=m.data_.size();s.retained=m.count_;s.cursor=m.cursor_;s.summary=m.summary_;
        auto h=bytes_digest(m.data_,m.backend_==Backend::Direct);
        for(auto x:m.roots_)h=Codec::mix(h^x);
        for(auto x:{m.summary_.events,m.summary_.duplicates,m.summary_.rescalings,m.summary_.strength,std::uint64_t(m.summary_.epoch),std::uint64_t(m.cursor_),std::uint64_t(m.count_),std::uint64_t(m.data_.size()),std::uint64_t(m.backend_),std::uint64_t(m.codec_->dimensions())})h=Codec::mix(h^x);
        s.digest=h;s.padding_digest=1469598103934665603ull;
        if(m.backend_==Backend::Direct){constexpr auto mask=meaningful_bytes();for(std::size_t i=0;i<m.data_.size();++i)if(!mask[i%sizeof(Fact)]){s.nonzero_padding+=m.data_[i]!=0;s.padding_digest=(s.padding_digest^m.data_[i])*1099511628211ull;}}
        return s;
    }
    static int selftest(){
        constexpr auto mask=meaningful_bytes();std::array<std::uint8_t,sizeof(Fact)> first{},second{};
        Fact f{{2,0,3,1,0,4},37,17,1};std::memcpy(first.data(),&f,sizeof(f));second=first;
        std::size_t padding=0;for(std::size_t i=0;i<mask.size();++i)if(!mask[i]){first[i]=0x11;second[i]=0xee;++padding;}
        if(!padding||bytes_digest(first,false)==bytes_digest(second,false)||bytes_digest(first,true)!=bytes_digest(second,true))throw std::runtime_error("Fact padding normalization failed");
        second[offsetof(Fact,weight)]^=1;if(bytes_digest(first,true)==bytes_digest(second,true))throw std::runtime_error("Semantic field was ignored by memory audit");
        Codec codec(128,123);Memory memory(codec,Backend::Direct,4096);memory.store(f);const auto before=inspect(memory);memory.retrieve({&f,1},1,.5);const auto after=inspect(memory);
        if(before.digest!=after.digest||before.cursor!=after.cursor||before.retained!=1)throw std::runtime_error("Read-only memory audit changed state");
        return 0;
    }
};
}
