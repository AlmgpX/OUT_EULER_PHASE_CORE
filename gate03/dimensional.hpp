// Copyright (c) 2026 Alex Merqury. See LICENSE.
#pragma once
#include "algebra.hpp"
#include <cmath>
namespace mdpv {
using Dimension=std::array<Rat,5>;
inline Dimension dim(int l,int m,int t,int q=0,int theta=0){return {Rat(l),Rat(m),Rat(t),Rat(q),Rat(theta)};}
enum Constant:unsigned {Hbar,C,G,KB,Epsilon0,EffectiveAction,Pi,Constants};
inline const std::array<Dimension,Constants> constant_dimensions={
    dim(2,1,-1),dim(1,0,-1),dim(3,-1,-2),dim(2,1,-2,0,-1),
    dim(-3,-1,2,2),dim(2,1,-1),dim(0,0,0)};
struct Quantity {
    Rat coefficient{1};std::array<Rat,Constants> powers{};
    friend bool operator==(const Quantity&,const Quantity&)=default;
    Dimension dimension()const{
        Dimension r{};for(unsigned c=0;c<Constants;++c)for(unsigned j=0;j<5;++j)r[j]=r[j]+powers[c]*constant_dimensions[c][j];return r;
    }
    static Quantity unit(Constant c){Quantity r;r.powers[c]=Rat(1);return r;}
};
inline Quantity times(Quantity a,const Quantity& b){a.coefficient=a.coefficient*b.coefficient;for(unsigned i=0;i<Constants;++i)a.powers[i]=a.powers[i]+b.powers[i];return a;}
inline Quantity over(Quantity a,const Quantity& b){a.coefficient=a.coefficient/b.coefficient;for(unsigned i=0;i<Constants;++i)a.powers[i]=a.powers[i]-b.powers[i];return a;}
inline Quantity sum(Quantity a,const Quantity& b){
    if(a.dimension()!=b.dimension())throw std::domain_error("DIMENSION_MISMATCH");
    if(a.powers!=b.powers)throw std::domain_error("UNREPRESENTABLE_SYMBOLIC_SUM");
    a.coefficient=a.coefficient+b.coefficient;return a;
}
inline Quantity unit_power(Quantity a,Rat exponent){
    if(a.coefficient!=Rat(1))throw std::domain_error("unit_power requires unit coefficient");
    for(auto& p:a.powers)p=p*exponent;return a;
}
inline Quantity natural_unit(unsigned axis){
    Quantity r;
    // L,M,T,Q,Theta: exact rational powers of formal constants.
    static const int h[5]={1,1,1,1,1}, c[5]={-3,1,-5,1,5},g[5]={1,-1,1,0,-1};
    if(axis>=5)throw std::out_of_range("dimension axis");
    r.powers[Hbar]=Rat(h[axis],2);r.powers[C]=Rat(c[axis],2);r.powers[G]=Rat(g[axis],2);
    if(axis==3){r.coefficient=Rat(2);r.powers[Pi]=Rat(1,2);r.powers[Epsilon0]=Rat(1,2);}
    if(axis==4)r.powers[KB]=Rat(-1);return r;
}
inline Quantity basis_for(const Dimension& d){
    Quantity r;
    for(unsigned a=0;a<5;++a){auto u=natural_unit(a);const auto factor=u.coefficient;u.coefficient=Rat(1);u=unit_power(u,d[a]);
        // Charge unit's factor two supports integer charge powers in this prototype.
        if(a==3 && d[a].n){if(d[a].d!=1||std::abs(std::int64_t(d[a].n))>20)throw std::domain_error("charge coefficient power domain");
            const auto v=std::int64_t(1)<<std::abs(d[a].n);u.coefficient=d[a].n<0?Rat(1,v):Rat(v);}
        (void)factor;r=times(r,u);
    }return r;
}
inline Quantity normalize(const Quantity& value,const Quantity& unit){
    if(value.dimension()!=unit.dimension())throw std::domain_error("NORMALIZATION_DIMENSION_MISMATCH");return over(value,unit);
}
struct ActionPhase {Quantity ratio;bool effective{};};
inline ActionPhase action_phase(const Quantity& s,const Quantity& a0){
    if(s.dimension()!=dim(2,1,-1)||a0.dimension()!=dim(2,1,-1)||a0.coefficient.n<=0)throw std::domain_error("ACTION_DIMENSION_OR_SCALE");
    return {over(s,a0),a0.powers[EffectiveAction]!=Rat(0)};
}
struct QuantizedPhase {std::uint8_t index{};std::int32_t winding{};Rat residual_pi{};};
inline QuantizedPhase phase12(const ActionPhase& p){
    auto ratio=p.ratio;auto expected=Quantity::unit(Pi);expected.coefficient=ratio.coefficient;
    if(ratio!=expected)throw std::domain_error("UNREPRESENTED_PI_MULTIPLE: retain symbolic U(S)");
    const auto scaled=ratio.coefficient*Rat(6);
    const std::int64_t numerator=2*std::int64_t(scaled.n)+scaled.d,den=2*std::int64_t(scaled.d);
    auto n=numerator/den;if(numerator<0 && numerator%den)--n;
    auto winding=n/12;auto index=n%12;if(index<0){index+=12;--winding;}
    return {static_cast<std::uint8_t>(index),narrow(winding),ratio.coefficient-Rat(n,6)};
}
inline Rat restore_phase_pi(const QuantizedPhase& p){return Rat(2)*Rat(p.winding)+Rat(p.index,6)+p.residual_pi;}
// Arbitrary numerical input conversion, explicit approximate/lossy boundary.
struct ApproximatePhase {std::uint8_t index{};std::int32_t winding{};double residual_radians{};};
inline ApproximatePhase approximate_phase12(double radians){
    if(!std::isfinite(radians)||std::abs(radians)>1e6)throw std::domain_error("finite bounded numerical phase required");
    constexpr double pi=3.14159265358979323846;
    const auto n=static_cast<std::int64_t>(std::floor(radians*6/pi+.5));auto w=n/12,k=n%12;if(k<0){k+=12;--w;}
    return {static_cast<std::uint8_t>(k),narrow(w),radians-double(n)*pi/6};
}
} // namespace mdpv
