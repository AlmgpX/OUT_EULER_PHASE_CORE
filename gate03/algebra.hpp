// Copyright (c) 2026 Alex Merqury. See LICENSE. Gate 03 experimental only.
#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <algorithm>

namespace mdpv {
struct Cost { std::uint64_t add{},multiply{},divide{},compare{},load{},store{}; };
inline std::int64_t add64(std::int64_t a,std::int64_t b,Cost* c=nullptr) {
    if(c){++c->add;c->compare+=2;}
    if((b>0 && a>INT64_MAX-b)||(b<0 && a<INT64_MIN-b)) throw std::overflow_error("int64 add");
    return a+b;
}
inline std::int64_t mul64(std::int64_t a,std::int64_t b,Cost* c=nullptr) {
    if(c){++c->multiply;c->compare+=4;}
    if(!a||!b)return 0;
    if(a==INT64_MIN || b==INT64_MIN)throw std::overflow_error("int64 product domain");
    const auto aa=a<0?-a:a,bb=b<0?-b:b;
    if(aa>INT64_MAX/bb)throw std::overflow_error("int64 product");
    return a*b;
}
inline std::int32_t narrow(std::int64_t a) {
    if(a<INT32_MIN||a>INT32_MAX)throw std::overflow_error("coefficient int32");
    return static_cast<std::int32_t>(a);
}
struct Rat {
    std::int32_t n=0,d=1;
    Rat()=default;
    Rat(std::int64_t a,std::int64_t b=1) {
        if(!b)throw std::domain_error("zero denominator");
        if(a==INT64_MIN||b==INT64_MIN)throw std::overflow_error("rational domain");
        if(b<0){a=-a;b=-b;}
        const auto g=std::gcd(a<0?-a:a,b);n=narrow(a/g);d=narrow(b/g);
    }
    friend bool operator==(const Rat&,const Rat&)=default;
    friend Rat operator+(Rat a,Rat b){return {add64(mul64(a.n,b.d),mul64(b.n,a.d)),mul64(a.d,b.d)};}
    friend Rat operator-(Rat a,Rat b){return a+Rat(-std::int64_t(b.n),b.d);}
    friend Rat operator*(Rat a,Rat b){return {mul64(a.n,b.n),mul64(a.d,b.d)};}
    friend Rat operator/(Rat a,Rat b){return {mul64(a.n,b.d),mul64(a.d,b.n)};}
    friend bool operator<(Rat a,Rat b){return mul64(a.n,b.d)<mul64(b.n,a.d);}
    double approx()const{return double(n)/d;}
};

struct Element {
    std::array<std::int32_t,8> c{};
    std::uint8_t denominator=0;
    friend bool operator==(const Element&,const Element&)=default;
    bool zero()const{return std::all_of(c.begin(),c.end(),[](auto v){return v==0;});}
    void validate()const{
        if(denominator>30)throw std::domain_error("invalid dyadic exponent");
        if(denominator && std::all_of(c.begin(),c.end(),[](auto v){return v%2==0;}))throw std::domain_error("noncanonical dyadic input");
    }
    static Element normalized(std::array<std::int64_t,8> a,unsigned s,Cost* cost=nullptr){
        if(s>60)throw std::overflow_error("dyadic exponent intermediate");
        if(std::all_of(a.begin(),a.end(),[](auto v){return v==0;}))return {};
        while(s && std::all_of(a.begin(),a.end(),[](auto v){return v%2==0;})){
            for(auto& v:a){v/=2;if(cost){++cost->divide;++cost->load;++cost->store;}}--s;
        }
        if(s>30)throw std::overflow_error("dyadic exponent output");
        Element result;result.denominator=static_cast<std::uint8_t>(s);
        for(unsigned i=0;i<8;++i){result.c[i]=narrow(a[i]);if(cost){++cost->load;++cost->store;}}
        return result;
    }
    static Element integer(std::int32_t n){Element r;r.c[0]=n;return r;}
    static Element phi(){Element r;r.c[4]=1;return r;}
};
// z^0..z^6 in the monic-remainder basis. Products never exceed z^6.
inline constexpr std::array<std::array<int,4>,7> zpower={{{1,0,0,0},{0,1,0,0},
    {0,0,1,0},{0,0,0,1},{-1,0,1,0},{0,-1,0,1},{-1,0,0,0}}};
inline Element add(const Element& a,const Element& b,Cost* cost=nullptr){
    a.validate();b.validate();
    const unsigned s=std::max(a.denominator,b.denominator);std::array<std::int64_t,8> r{};
    for(unsigned i=0;i<8;++i){
        if(cost)cost->load+=2;
        r[i]=add64(mul64(a.c[i],std::int64_t(1)<<(s-a.denominator),cost),
                   mul64(b.c[i],std::int64_t(1)<<(s-b.denominator),cost),cost);
        if(cost)++cost->store;
    }return Element::normalized(r,s,cost);
}
inline Element negate(const Element& a){a.validate();std::array<std::int64_t,8> r{};for(unsigned i=0;i<8;++i)r[i]=-std::int64_t(a.c[i]);return Element::normalized(r,a.denominator);}
inline Element multiply(const Element& a,const Element& b,Cost* cost=nullptr){
    a.validate();b.validate();
    std::array<std::int64_t,8> r{};
    for(unsigned i=0;i<8;++i)for(unsigned j=0;j<8;++j){
        if(cost){cost->load+=2;++cost->compare;}
        if(!a.c[i]||!b.c[j])continue;
        const auto v=mul64(a.c[i],b.c[j],cost);const auto p=i/4+j/4;
        for(unsigned z=0;z<4;++z){
            if(cost)++cost->load;
            const int k=zpower[i%4+j%4][z];if(!k)continue;
            const auto term=mul64(v,k,cost);
            const unsigned first=p==2?0:p,last=p==2?1:p;
            for(unsigned f=first;f<=last;++f){r[4*f+z]=add64(r[4*f+z],term,cost);if(cost){++cost->load;++cost->store;}}
        }
    }return Element::normalized(r,unsigned(a.denominator)+b.denominator,cost);
}
inline Element scale2(const Element& a,int ell){
    a.validate();
    if(ell<-30||ell>30)throw std::overflow_error("scale domain");
    std::array<std::int64_t,8> r{};int s=int(a.denominator)+ell;
    for(unsigned i=0;i<8;++i)r[i]=s<0?mul64(a.c[i],std::int64_t(1)<<(-s)):a.c[i];
    return Element::normalized(r,unsigned(std::max(0,s)));
}
inline Element phase(int k){
    k%=12;if(k<0)k+=12;Element r=Element::integer(1),z;z.c[1]=1;
    for(int i=0;i<k;++i)r=multiply(r,z);return r;
}
inline Element power(Element a,unsigned n){Element r=Element::integer(1);while(n){if(n&1)r=multiply(r,a);n>>=1;if(n)a=multiply(a,a);}return r;}
inline Element conjugate(const Element& a){
    a.validate();
    Element r;for(unsigned i=0;i<8;++i){auto term=phase(-int(i%4));if(i>=4)term=multiply(term,Element::phi());
        r=add(r,scale2(multiply(Element::integer(a.c[i]),term),a.denominator));}return r;
}
// Evaluation boundary ONLY; not used for exact coefficient arithmetic.
inline double real_approx(const Element& a){
    a.validate();
    constexpr double sqrt3=1.7320508075688772935,phi=1.6180339887498948482;
    const double v=a.c[0]+a.c[1]*sqrt3/2+a.c[2]*.5;
    const double w=a.c[4]+a.c[5]*sqrt3/2+a.c[6]*.5;
    return (v+phi*w)/double(std::uint64_t(1)<<a.denominator);
}
inline double imag_approx(const Element& a){
    a.validate();
    constexpr double sqrt3=1.7320508075688772935,phi=1.6180339887498948482;
    return (a.c[1]*.5+a.c[2]*sqrt3/2+a.c[3]+phi*(a.c[5]*.5+a.c[6]*sqrt3/2+a.c[7]))/double(std::uint64_t(1)<<a.denominator);
}
} // namespace mdpv
