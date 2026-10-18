// Copyright (c) 2026 Alex Merqury. See LICENSE.
#include "algebra.hpp"
#include "dimensional.hpp"
#include "fiber.hpp"
#include "out/euler_phase.hpp"
#include <chrono>
#include <complex>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>
#include <random>
#include <string>
using namespace mdpv;
namespace {
unsigned checks=0;
void require(bool v,const char* name){++checks;if(!v)throw std::runtime_error(name);}
template<class F>void rejects(F f,const char* name){bool failed=false;try{f();}catch(const std::exception&){failed=true;}require(failed,name);}
struct RationalElement {
    std::array<Rat,8> c{};
    static RationalElement from(const Element& a){RationalElement r;for(unsigned i=0;i<8;++i)r.c[i]=Rat(a.c[i],std::int64_t(1)<<a.denominator);return r;}
};
RationalElement rational_add(RationalElement a,const RationalElement& b){for(unsigned i=0;i<8;++i)a.c[i]=a.c[i]+b.c[i];return a;}
RationalElement rational_mul(const RationalElement& a,const RationalElement& b){
    RationalElement r;for(unsigned i=0;i<8;++i)for(unsigned j=0;j<8;++j){auto v=a.c[i]*b.c[j];const auto p=i/4+j/4;
        for(unsigned z=0;z<4;++z){const int k=zpower[i%4+j%4][z];if(!k)continue;
            for(unsigned f=p==2?0:p;f<=(p==2?1:p);++f)r.c[4*f+z]=r.c[4*f+z]+v*Rat(k);}}
    return r;
}
void emit(std::ostream& out,const Element& a){out<<unsigned(a.denominator);for(auto x:a.c)out<<','<<x;}
Element random_element(std::mt19937& rng){std::array<std::int64_t,8> c{};for(auto& v:c)v=int(rng()%15)-7;return Element::normalized(c,rng()%5);}
void tests(const std::filesystem::path& dir,bool mutant){
    const auto one=Element::integer(1),phi=Element::phi();
    require(power(phi,5)==add(multiply(Element::integer(5),phi),Element::integer(3)),"phi^5");
    require(power(phi,10)==add(multiply(Element::integer(55),phi),Element::integer(34)),"phi^10");
    require(phase(mutant?5:6)==Element::integer(-1),"zeta^6");require(phase(12)==one,"zeta^12");
    require(add(add(one,phase(4)),phase(8)).zero(),"third roots cancellation");
    require(multiply(phi,phi)==add(phi,one),"phi defining relation");
    require(phase(4)==add(phase(2),Element::integer(-1)),"zeta defining relation");
    require(scale2(Element::integer(2),1)==one,"canonical dyadic");
    rejects([&]{(void)add(Element::integer(INT32_MAX),one);},"int32 overflow detection");
    rejects([&]{(void)negate(Element::integer(INT32_MIN));},"negation overflow");
    rejects([&]{(void)scale2(one,31);},"denominator overflow");
    Element invalid=one;invalid.denominator=255;
    rejects([&]{(void)add(invalid,one);},"malformed input exponent before shift");
    rejects([&]{(void)multiply(invalid,one);},"malformed input multiplication");
    rejects([&]{(void)real_approx(invalid);},"malformed input projection");
    invalid=Element::integer(2);invalid.denominator=1;
    rejects([&]{(void)scale2(invalid,1);},"noncanonical input rejection");
    std::array<std::int64_t,8> reduced{};reduced[0]=std::int64_t(INT32_MAX)*2;
    require(Element::normalized(reduced,1)==Element::integer(INT32_MAX),"normalize before narrowing");
    rejects([&]{(void)mul64(INT64_MAX,2);},"int64 multiplication guard");
    rejects([&]{(void)add64(INT64_MAX,1);},"int64 addition guard");
    Element unchanged=Element::integer(INT32_MAX);try{unchanged=add(unchanged,one);}catch(const std::overflow_error&){}
    require(unchanged==Element::integer(INT32_MAX),"transactional overflow");
    std::ofstream oracle(dir/"exact_cases.csv");oracle<<"id,op,a_s,a0,a1,a2,a3,a4,a5,a6,a7,b_s,b0,b1,b2,b3,b4,b5,b6,b7,r_s,r0,r1,r2,r3,r4,r5,r6,r7\n";
    std::mt19937 rng(31001);
    for(unsigned i=0;i<4096;++i){auto a=random_element(rng),b=random_element(rng),c=random_element(rng);
        require(add(a,b)==add(b,a),"commutative addition");require(multiply(a,b)==multiply(b,a),"commutative multiplication");
        require(multiply(multiply(a,b),c)==multiply(a,multiply(b,c)),"associativity");
        require(multiply(a,add(b,c))==add(multiply(a,b),multiply(a,c)),"distributivity");
        require(add(a,negate(a)).zero(),"inverse addition");
        require(conjugate(conjugate(a))==a,"conjugation inverse");
        require(multiply(multiply(a,phase(int(i))),phase(-int(i)))==a,"bind unbind");
        for(unsigned op=0;op<2;++op){const auto r=op?multiply(a,b):add(a,b);oracle<<i<<','<<(op?"mul":"add")<<',';emit(oracle,a);oracle<<',';emit(oracle,b);oracle<<',';emit(oracle,r);oracle<<'\n';
            auto ra=RationalElement::from(a),rb=RationalElement::from(b),rr=op?rational_mul(ra,rb):rational_add(ra,rb);
            for(unsigned k=0;k<8;++k)require(rr.c[k]==Rat(r.c[k],std::int64_t(1)<<r.denominator),"ordinary rational control");}
    }
    for(unsigned axis=0;axis<5;++axis){auto u=natural_unit(axis);Dimension d{};d[axis]=Rat(1);require(u.dimension()==d,"Planck dimension");}
    const std::array<Dimension,4> physical={dim(1,1,-1),dim(2,1,-2),dim(0,0,1),dim(2,1,-1)};
    std::ofstream dimensions(dir/"dimensions.csv");dimensions<<"test,status\n";
    for(auto d:physical){auto basis=basis_for(d);auto x=basis;x.coefficient=x.coefficient*Rat(7,8);
        auto n=normalize(x,basis);require(n.dimension()==dim(0,0,0),"dimensionless normalized");require(times(n,basis)==x,"physical roundtrip");dimensions<<"physical_normalization,PASS\n";}
    for(unsigned i=0;i<1000;++i){Dimension a{},b{};for(unsigned j=0;j<5;++j){a[j]=Rat(int(rng()%7)-3,2);b[j]=Rat(int(rng()%7)-3,2);}if(a==b)continue;
        // Rational charge roots are outside this monomial coefficient API: use L,M,T,Theta only.
        a[3]=b[3]=Rat(0);if(a==b)continue;
        auto x=basis_for(a),y=basis_for(b);rejects([&]{(void)sum(x,y);},"random incompatible addition");
        rejects([&]{(void)normalize(x,y);},"random incompatible normalization");
    }
    rejects([&]{(void)sum(Quantity::unit(Hbar),Quantity::unit(EffectiveAction));},"unrepresented same dimension sum");
    for(auto base:{Quantity::unit(Hbar),Quantity::unit(EffectiveAction)})for(int n=-511;n<=511;++n){
        Quantity s=times(base,Quantity::unit(Pi));s.coefficient=Rat(n,97);auto p=action_phase(s,base);auto q=phase12(p);
        require(restore_phase_pi(q)==Rat(n,97),"phase roundtrip with residual");
        require(!(Rat(1,12)<q.residual_pi) && !(q.residual_pi<Rat(-1,12)),"quantization error bound");
        auto antipode=s;antipode.coefficient=antipode.coefficient+Rat(1);auto opposite=phase12(action_phase(antipode,base));
        require(opposite.index==(q.index+6)%12,"action pi opposition");
    }
    rejects([&]{(void)action_phase(natural_unit(0),Quantity::unit(Hbar));},"length is not action");
    rejects([&]{(void)phase12(action_phase(Quantity::unit(Hbar),Quantity::unit(Hbar)));},"arbitrary symbolic action retained");
    for(double r:{-100.1,-1.0,0.0,.3,2.0,100.1}){auto q=approximate_phase12(r);constexpr double pi=3.14159265358979323846;
        const auto restored=(2*q.winding+double(q.index)/6)*pi+q.residual_radians;
        require(std::abs(restored-r)<1e-12,"explicit floating phase residual");require(std::abs(q.residual_radians)<=pi/12+1e-12,"floating phase bound");}
    std::ofstream summary(dir/"ab_tests.json");summary<<"{\"assertions\":"<<checks<<",\"status\":\"PASS\",\"oracle_seed\":31001,\"exact_rows\":8192}\n";
}
std::uint64_t sink=0;
template<class F>void benchmark(std::ostream& out,const char* name,unsigned bytes,F f){
    constexpr unsigned count=100000;
    for(unsigned repeat=0;repeat<7;++repeat){const auto start=std::chrono::steady_clock::now();std::uint64_t checksum=0;
        for(unsigned i=0;i<count;++i)checksum+=f(i);
        const auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/count;sink^=checksum;
        out<<name<<','<<repeat<<','<<count<<','<<bytes<<','<<(4096/bytes)<<','<<ns<<','<<checksum<<'\n';}
}
void benches(const std::filesystem::path& dir){
    std::mt19937 rng(32001);std::array<Element,256> a,b;std::array<RationalElement,256> ra,rb;
    std::array<std::complex<float>,256> fa,fb;
    for(unsigned i=0;i<256;++i){a[i]=random_element(rng);b[i]=random_element(rng);ra[i]=RationalElement::from(a[i]);rb[i]=RationalElement::from(b[i]);
        fa[i]={float(real_approx(a[i])),float(imag_approx(a[i]))};fb[i]={float(real_approx(b[i])),float(imag_approx(b[i]))};}
    std::ofstream out(dir/"operators.csv");out<<std::setprecision(12)<<"method,repeat,operations,bytes_per_state,states_in_4096,ns_per_operation,checksum\n";
    benchmark(out,"algebra8_add",sizeof(Element),[&](unsigned i){return std::uint32_t(add(a[i%256],b[i%256]).c[i%8]);});
    benchmark(out,"algebra8_mul",sizeof(Element),[&](unsigned i){return std::uint32_t(multiply(a[i%256],b[i%256]).c[i%8]);});
    benchmark(out,"rational8_add",sizeof(RationalElement),[&](unsigned i){return std::uint32_t(rational_add(ra[i%256],rb[i%256]).c[i%8].n);});
    benchmark(out,"rational8_mul",sizeof(RationalElement),[&](unsigned i){return std::uint32_t(rational_mul(ra[i%256],rb[i%256]).c[i%8].n);});
    benchmark(out,"float32_complex_mul",sizeof(std::complex<float>),[&](unsigned i){auto v=fa[i%256]*fb[i%256];return std::uint32_t(std::abs(v.real())*10000);});
    benchmark(out,"phase12_four_bind",2,[&](unsigned i){unsigned v=0;for(unsigned j=0;j<4;++j)v|=(((i>>(4*j))%12+((i*17)>>(4*j))%12)%12)<<(4*j);return v;});
    benchmark(out,"historical_phase16_four_bind",sizeof(out::euler::State),[&](unsigned i){return out::euler::bind(static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(i*17));});
    Cost c;for(unsigned i=0;i<256;++i)(void)multiply(a[i],b[i],&c);
    std::ofstream costs(dir/"source_cost.csv");costs<<"method,samples,add,multiply,divide,compare,scalar_load,scalar_store\nalgebra8_mul,256,"<<c.add<<','<<c.multiply<<','<<c.divide<<','<<c.compare<<','<<c.load<<','<<c.store<<'\n';
    std::ofstream boundary(dir/"float_boundary.csv");boundary<<"samples,max_real_error,max_imag_error\n";double er=0,ei=0;
    for(unsigned i=0;i<256;++i){auto exact=multiply(a[i],b[i]);auto fp=fa[i]*fb[i];er=std::max(er,std::abs(real_approx(exact)-fp.real()));ei=std::max(ei,std::abs(imag_approx(exact)-fp.imag()));}
    boundary<<256<<','<<std::setprecision(15)<<er<<','<<ei<<'\n';
}
void policy(const std::filesystem::path& dir){
    fiber::Bank bank;std::mt19937 rng(33001);std::ofstream out(dir/"policy.csv");
    out<<"sample,teacher,original,unit_roundtrip,linear12_quantized,actionbasis_off,original_ns,roundtrip_ns,linear12_ns\n";
    for(unsigned i=0;i<8192;++i){fiber::Observation o;o.danger=float(rng()%10001)/10000;o.need=float(rng()%10001)/10000;o.health=float(rng()%10001)/10000;
        o.cue=std::uint8_t(rng()%4);o.enemy=1;o.ally=2;o.visible=true;o.aid=.5f;o.distance=12;const auto teacher=fiber::Bank::teacher(o.danger,o.need,o.health,o.cue);
        std::array<fiber::Action,4> actions{};std::array<double,3> ns{};
        for(unsigned method=0;method<4;++method){auto input=o;const auto t=std::chrono::steady_clock::now();
            if(method==1){ // A normalized same-unit ratio is exact; only float boundary remains.
                // Danger stays dimensionless. Physical examples are separate tests.
                const Quantity unit;auto x=unit;x.coefficient=Rat(std::lround(o.danger*10000),10000);
                input.danger=float(normalize(x,unit).coefficient.approx());
                require(times(normalize(x,unit),unit)==x,"policy unit restore");
            }
            if(method==2){input.danger=std::round(o.danger*12)/12;input.need=std::round(o.need*12)/12;input.health=std::round(o.health*12)/12;}
            fiber::Mind mind;actions[method]=bank.decide(mind,input,fiber::Guard,.7f,0,33001,i,100,fiber::Mode::Strict).action;
            if(method<3)ns[method]=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count();
        }
        require(actions[0]==actions[1],"lossless units preserve policy");require(actions[0]==actions[3],"action basis cannot alter dimensionless policy");
        out<<i<<','<<unsigned(teacher);for(auto a:actions)out<<','<<unsigned(a);for(auto t:ns)out<<','<<t;out<<'\n';
    }
    std::ofstream meta(dir/"policy_metadata.json");meta<<"{\"seed\":33001,\"samples\":8192,\"bank_bytes\":"<<bank.bytes()<<",\"bank_checksum\":"<<bank.checksum()<<",\"teacher\":\"unchanged native procedural Bank teacher; not game-quality oracle\",\"action_basis_ablation\":\"off preserves dimensionless inputs; dimensional rejection tested separately\"}\n";
}
}
int main(int argc,char**argv){try{
    if(argc<3)throw std::runtime_error("--verify|--bench OUTPUT [--mutate]");std::filesystem::path dir(argv[2]);std::filesystem::create_directories(dir);
    const std::string mode=argv[1];if(mode=="--verify")tests(dir,argc>3);else if(mode=="--bench"){benches(dir);policy(dir);}else throw std::runtime_error("unknown command");
    std::cout<<mode<<" completed assertions="<<checks<<" checksum="<<sink<<'\n';return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
