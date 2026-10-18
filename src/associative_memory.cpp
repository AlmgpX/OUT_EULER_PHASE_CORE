// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
#include "out/associative_memory.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace out::associative {
const std::array<std::int16_t,16> cosine64={64,59,45,24,0,-24,-45,-59,-64,-59,-45,-24,0,24,45,59};
const std::array<std::int16_t,16> sine64={0,24,45,59,64,59,45,24,0,-24,-45,-59,-64,-59,-45,-24};
namespace {
const std::array<float,16> cf={1.f,.9238795325f,.7071067812f,.3826834324f,0.f,-.3826834324f,-.7071067812f,-.9238795325f,-1.f,-.9238795325f,-.7071067812f,-.3826834324f,0.f,.3826834324f,.7071067812f,.9238795325f};
const std::array<float,16> sf={0.f,.3826834324f,.7071067812f,.9238795325f,1.f,.9238795325f,.7071067812f,.3826834324f,0.f,-.3826834324f,-.7071067812f,-.9238795325f,-1.f,-.9238795325f,-.7071067812f,-.3826834324f};
unsigned nibble(std::span<const euler::State> code,unsigned j) {return (code[j/4]>>(4*(j%4)))&15;}
unsigned phase(const std::uint8_t* p,unsigned j) {return (p[j/2]>>(4*(j%2)))&15;}
void phase(std::uint8_t* p,unsigned j,unsigned q) {
    const unsigned s=4*(j%2);p[j/2]=static_cast<std::uint8_t>((p[j/2]&~(15u<<s))|((q&15)<<s));
}
template<class T> T read(const std::uint8_t* p,std::size_t i) {T value;std::memcpy(&value,p+i*sizeof(T),sizeof(T));return value;}
template<class T> void write(std::uint8_t* p,std::size_t i,T value) {std::memcpy(p+i*sizeof(T),&value,sizeof(T));}
std::uint64_t key(const Fact& f,unsigned channel) {
    std::uint64_t h=1469598103934665603ull;
    for(unsigned r=0;r<(channel?6u:5u);++r) {h^=f.value[r];h*=1099511628211ull;}return h;
}
bool equal(const Fact& a,const Fact& b,unsigned channel) {
    for(unsigned r=0;r<(channel?6u:5u);++r) if(a.value[r]!=b.value[r]) return false;return true;
}
}
unsigned nearest_phase(std::int64_t real,std::int64_t imag) noexcept {
    unsigned best=0;auto maximum=std::numeric_limits<std::int64_t>::min();
    for(unsigned q=0;q<16;++q) {const auto dot=real*cosine64[q]+imag*sine64[q];if(dot>maximum){maximum=dot;best=q;}}
    return best;
}
std::uint32_t integer_sqrt(std::uint64_t x) noexcept {
    std::uint64_t answer=0,bit=std::uint64_t(1)<<62;
    while(bit>x)bit>>=2;
    while(bit){if(x>=answer+bit){x-=answer+bit;answer=(answer>>1)+bit;}else answer>>=1;bit>>=2;}
    return static_cast<std::uint32_t>(answer);
}
std::uint64_t Codec::mix(std::uint64_t z) noexcept {
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;z=(z^(z>>27))*0x94d049bb133111ebull;return z^(z>>31);
}
Codec::Codec(unsigned dimensions,std::uint64_t seed,bool allocate,bool binary):dimensions_(dimensions),seed_(seed),binary_(binary) {
    if(dimensions<4 || dimensions>max_dimensions || (dimensions&(dimensions-1)))throw std::invalid_argument("Dimensions must be powers of two in [4,1024]");
    if(!allocate)return;
    symbols_.resize(symbol_bytes(dimensions,binary)/sizeof(euler::State));
    for(unsigned r=0;r<roles;++r) for(unsigned v=0;v<vocabulary;++v) for(unsigned w=0;w<dimensions/4;++w) {
        euler::Coordinates q{};
        const unsigned odd=static_cast<unsigned>(mix(seed+r*19+73))|1u,offset=static_cast<unsigned>(mix(seed+r*17+31));
        for(unsigned lane=0;lane<4;++lane) {
            const unsigned j=(odd*(w*4+lane)+offset)&(dimensions-1);
            // Shared symbol content, role-dependent coordinate permutation and key.
            const auto content=mix(seed^(std::uint64_t(v+1)*0x9e3779b97f4a7c15ull)^j);
            q[lane]=static_cast<std::uint8_t>((content+mix(seed^(r+1)*0x1234567ull^(w*4+lane)))&15);
        }
        if(!binary)symbols_[(r*vocabulary+v)*(dimensions/4)+w]=euler::pack(q);
        else for(unsigned lane=0;lane<4;++lane){const unsigned j=w*4+lane;symbols_[(r*vocabulary+v)*((dimensions+15)/16)+j/16]|=static_cast<euler::State>((q[lane]>>3)<<(j%16));}
    }
}
void Codec::encode(const Fact& f,unsigned channel,bool xor_binding,std::span<euler::State> out) const noexcept {
    encode_roles(f,channel?63u:31u,xor_binding,out);
}
void Codec::encode_roles(const Fact& f,unsigned mask,bool xor_binding,std::span<euler::State> out) const noexcept {
    const unsigned words=dimensions_/4;
    if(out.size()<words||symbols_.empty()||std::any_of(f.value.begin(),f.value.end(),[](auto v){return v>=vocabulary;})){std::fill(out.begin(),out.end(),euler::State{});return;}
    std::fill_n(out.begin(),words,euler::State{});
    if(xor_binding) {
        const unsigned bits=(dimensions_+15)/16;
        if(binary_)for(unsigned r=0;r<roles;++r){if(mask&(1u<<r))for(unsigned w=0;w<bits;++w)out[w]^=symbols_[(r*vocabulary+f.value[r])*bits+w];}
        else for(unsigned r=0;r<roles;++r){if(mask&(1u<<r))for(unsigned j=0;j<dimensions_;++j){const auto word=symbols_[(r*vocabulary+f.value[r])*words+j/4];const auto bit=(word>>(4*(j%4)+3))&1;out[j/16]^=static_cast<euler::State>(bit<<(j%16));}}
        return;
    }
    if(binary_)return;
    for(unsigned r=0;r<roles;++r) if(mask&(1u<<r))for(unsigned w=0;w<words;++w) {
        const auto term=symbols_[(r*vocabulary+f.value[r]) * words+w];
        out[w]=xor_binding?static_cast<euler::State>(out[w]^term):euler::bind(out[w],term);
    }
}
std::size_t Memory::payload_bytes(Backend b,unsigned d) noexcept {
    switch(b){
    case Backend::Stock:return 0;
    case Backend::Direct:return sizeof(Fact);
    case Backend::Xor:return 2*d*sizeof(std::int16_t);
    case Backend::Float:return 4*d*sizeof(float);
    case Backend::Accumulator:return 4*d*sizeof(std::int16_t);
    case Backend::Phase4:return 2*(d/2+(d+7)/8);
    default:return 2*(d/2+d);
    }
}
Memory::Memory(const Codec& codec,Backend b,std::size_t budget):codec_(&codec),backend_(b) {
    if(budget<sizeof(*this)+payload_bytes(b,codec.dimensions()))throw std::invalid_argument("Memory does not fit node budget");
    const auto required=b==Backend::Direct?((budget-sizeof(*this))/sizeof(Fact))*sizeof(Fact):payload_bytes(b,codec.dimensions());
    data_.resize(required);
}
void Memory::reset_payload() noexcept {std::fill(data_.begin(),data_.end(),std::uint8_t{});roots_.fill(0);cursor_=count_=0;}
void Memory::advance(std::uint32_t tick) noexcept {
    const auto epoch=tick/600;
    if(epoch!=summary_.epoch){reset_payload();summary_.epoch=epoch;summary_.strength=0;}
}
bool Memory::seen(std::uint32_t root) noexcept {
    const auto a=Codec::mix(root^0xabcdef1234ull),b=Codec::mix(root^0x987654321ull);
    const unsigned x=static_cast<unsigned>(a&255),y=static_cast<unsigned>(b&255);
    const bool duplicate=(roots_[x/64]&(std::uint64_t(1)<<(x%64)))&&(roots_[y/64]&(std::uint64_t(1)<<(y%64)));
    roots_[x/64]|=std::uint64_t(1)<<(x%64);roots_[y/64]|=std::uint64_t(1)<<(y%64);return duplicate;
}
bool Memory::store(const Fact& f) noexcept {
    if(!f.weight || f.weight>8 || f.weight< -8 || std::any_of(f.value.begin(),f.value.end(),[](auto v){return v>=vocabulary;}))return false;
    advance(f.tick);
    if(backend_==Backend::Stock)return false;
    // Direct control has exact deduplication for resident records, no Bloom limitation.
    if(backend_==Backend::Direct) {
        const auto slots=data_.size()/sizeof(Fact);if(!slots)return false;
        for(std::size_t i=0;i<count_;++i)if(read<Fact>(data_.data(),i).root==f.root){++summary_.duplicates;return false;}
        write(data_.data(),cursor_,f);cursor_=(cursor_+1)%slots;count_=std::min(count_+1,slots);
    } else {
        if(seen(f.root)){++summary_.duplicates;return false;}
        const unsigned d=codec_->dimensions();
        std::array<euler::State,max_dimensions/4> words{};
        for(unsigned c=0;c<2;++c) {
            codec_->encode(f,c,backend_==Backend::Xor,{words.data(),d/4});
            auto* data=data_.data()+c*(data_.size()/2);
            if(backend_==Backend::Float) {
                for(unsigned j=0;j<d;++j) {
                    const auto q=nibble(words,j);
                    write<float>(data,2*j,read<float>(data,2*j)+f.weight*cf[q]);
                    write<float>(data,2*j+1,read<float>(data,2*j+1)+f.weight*sf[q]);
                }
            } else if(backend_==Backend::Xor || backend_==Backend::Accumulator) {
                const unsigned components=backend_==Backend::Xor?d:2*d;
                bool rescale=false;
                for(unsigned j=0;j<components;++j) if(std::abs(int(read<std::int16_t>(data,j)))>30000-512)rescale=true;
                if(rescale){for(unsigned j=0;j<components;++j)write<std::int16_t>(data,j,static_cast<std::int16_t>(read<std::int16_t>(data,j)/2));++summary_.rescalings;}
                for(unsigned j=0;j<d;++j) {
                    const auto q=nibble(words,j);
                    if(backend_==Backend::Xor)write<std::int16_t>(data,j,static_cast<std::int16_t>(read<std::int16_t>(data,j)+f.weight*(((words[j/16]>>(j%16))&1)?-1:1)));
                    else {
                        write<std::int16_t>(data,2*j,static_cast<std::int16_t>(read<std::int16_t>(data,2*j)+f.weight*cosine64[q]));
                        write<std::int16_t>(data,2*j+1,static_cast<std::int16_t>(read<std::int16_t>(data,2*j+1)+f.weight*sine64[q]));
                    }
                }
            } else {
                auto* extra=data+d/2;
                bool rescale=false;
                if(backend_!=Backend::Phase4)for(unsigned j=0;j<d;++j)if(extra[j]>240)rescale=true;
                if(rescale){for(unsigned j=0;j<d;++j)extra[j]/=2;++summary_.rescalings;}
                for(unsigned j=0;j<d;++j) {
                    const auto old=phase(data,j),q=nibble(words,j);
                    // Phase-only is deliberately lossy: one unit proxy after each projection.
                    const unsigned magnitude=backend_==Backend::Phase4?((extra[j/8]>>(j%8))&1):extra[j];
                    const std::int64_t real=std::int64_t(magnitude)*cosine64[old]+f.weight*cosine64[q];
                    const std::int64_t imag=std::int64_t(magnitude)*sine64[old]+f.weight*sine64[q];
                    phase(data,j,nearest_phase(real,imag));
                    if(backend_==Backend::Phase4) {
                        const auto mask=static_cast<std::uint8_t>(1u<<(j%8));
                        extra[j/8]=static_cast<std::uint8_t>((extra[j/8]&~mask)|((real||imag)?mask:0));
                    } else extra[j]=static_cast<std::uint8_t>(std::min<std::uint32_t>(255,(integer_sqrt(static_cast<std::uint64_t>(real*real+imag*imag))+32)/64));
                }
            }
        }
    }
    ++summary_.events;summary_.strength+=static_cast<std::uint64_t>(std::abs(f.weight));return true;
}
double Memory::score(unsigned channel,std::span<const euler::State> code,std::span<const euler::State> context) const noexcept {
    const unsigned d=codec_->dimensions();const auto* data=data_.data()+channel*(data_.size()/2);
    double dot=0,norm=0;
    for(unsigned j=0;j<d;++j) {
        auto q=backend_==Backend::Xor?((code[j/16]>>(j%16))&1):nibble(code,j);if(backend_==Backend::Shuffled)q=(q+((j*11+7)&15))&15;
        double real=0,imag=0,cr=euler::cosine[q],ci=euler::sine[q];
        if(backend_==Backend::Xor){real=read<std::int16_t>(data,j);cr=q?-1.:1.;ci=0.;}
        else if(backend_==Backend::Float){real=read<float>(data,2*j);imag=read<float>(data,2*j+1);}
        else if(backend_==Backend::Accumulator){real=read<std::int16_t>(data,2*j)/64.;imag=read<std::int16_t>(data,2*j+1)/64.;}
        else {
            const auto old=phase(data,j);const auto* extra=data+d/2;
            const unsigned mag=backend_==Backend::Phase4?((extra[j/8]>>(j%8))&1):extra[j];
            real=double(mag)*cosine64[old]/64.;imag=double(mag)*sine64[old]/64.;
        }
        norm+=real*real+imag*imag;
        if(backend_==Backend::Xor){if((context[j/16]>>(j%16))&1)real=-real;}
        else {const auto c=nibble(context,j);const double x=real*euler::cosine[c]+imag*euler::sine[c];imag=imag*euler::cosine[c]-real*euler::sine[c];real=x;}
        dot+=real*cr+imag*ci;
    }
    return norm>0?dot/std::sqrt(norm*d):0.;
}
Answer Memory::retrieve(std::span<const Fact> candidates,unsigned channel,double threshold,double margin) const noexcept {
    Answer answer;
    if(channel>1 || candidates.empty() || candidates.size()>max_candidates || backend_==Backend::Stock || backend_==Backend::Muted || !summary_.strength)return answer;
    for(const auto& f:candidates)for(auto v:f.value)if(v>=vocabulary)return answer;
    std::array<double,max_candidates> scores{};
    if(backend_==Backend::Direct) {
        // Ephemeral query index; no persistent extra index and no heap allocation.
        std::array<std::int16_t,512> index;index.fill(-1);
        for(unsigned i=0;i<candidates.size();++i){auto slot=key(candidates[i],channel)&511;while(index[slot]>=0)slot=(slot+1)&511;index[slot]=static_cast<std::int16_t>(i);}
        for(std::size_t r=0;r<count_;++r) {
            const auto fact=read<Fact>(data_.data(),r);auto slot=key(fact,channel)&511;
            while(index[slot]>=0){const unsigned i=static_cast<unsigned>(index[slot]);if(equal(fact,candidates[i],channel)){scores[i]+=fact.weight;break;}slot=(slot+1)&511;}
        }
    } else {
        std::array<euler::State,max_dimensions/4> code{},context{};
        unsigned known=channel?63u:31u;
        for(unsigned r=0;r<roles;++r)for(const auto& f:candidates)if(f.value[r]!=candidates[0].value[r])known &= ~(1u<<r);
        codec_->encode_roles(candidates[0],known,backend_==Backend::Xor,{context.data(),codec_->dimensions()/4});
        for(unsigned i=0;i<candidates.size();++i){codec_->encode(candidates[i],channel,backend_==Backend::Xor,{code.data(),codec_->dimensions()/4});
            for(unsigned w=0;w<codec_->dimensions()/4;++w)code[w]=backend_==Backend::Xor?static_cast<euler::State>(code[w]^context[w]):euler::unbind(code[w],context[w]);
            scores[i]=score(channel,{code.data(),codec_->dimensions()/4},{context.data(),codec_->dimensions()/4});}
    }
    int best=-1;double top=-2,second=-2;
    for(unsigned i=0;i<candidates.size();++i) {
        if(scores[i]>top){second=top;top=scores[i];best=static_cast<int>(i);}else second=std::max(second,scores[i]);
    }
    answer.score=top;answer.runner_up=second;answer.confidence=std::max(0.,std::min(1.,top));
    // Direct storage can return any exact present candidate in an ambiguous set.
    if(top>=threshold && (backend_==Backend::Direct || top-second>=margin))answer.index=best;
    return answer;
}
void Memory::erase() noexcept {reset_payload();summary_.strength=0;}
std::uint64_t Memory::digest() const noexcept {
    std::uint64_t h=1469598103934665603ull;for(auto b:data_)h=(h^b)*1099511628211ull;
    for(auto x:roots_)h=Codec::mix(h^x);return Codec::mix(h^summary_.events^summary_.duplicates^summary_.strength^summary_.epoch);
}
bool Memory::all_zero() const noexcept {return std::all_of(data_.begin(),data_.end(),[](auto v){return v==0;});}
void Memory::corrupt_for_test() noexcept {std::fill(data_.begin(),data_.end(),std::uint8_t{});}
} // namespace out::associative
