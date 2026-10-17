#include "out/euler_phase.hpp"
#include "float64.hpp"
#include "allocation_counter.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

using namespace out::euler;
using Binary = State(*)(State, State);
static State carry_mutant(State a, State b) { return static_cast<State>(a+b); }
static bool vectors(Binary op) {
    return op(0x1234,0x89AB)==0x9BDF && unbind(0x9BDF,0x89AB)==0x1234 &&
           op(0x000F,0x0001)==0 && op(0xFFFF,0x1111)==0 && opposite(0x1234)==0x9ABC;
}
static double table_error(const std::array<double,16>& c) {
    double error = 0.;
    for (unsigned q=0; q<16; ++q) error=std::max(error,std::abs(c[q]-reference::phi(q).real()));
    return error;
}
struct Checks {
    std::uint64_t total{}, failed{};
    void operator()(bool ok, const char* what) {
        ++total;
        if (!ok) { if(failed < 12) std::cerr << "FAIL " << what << '\n'; ++failed; }
    }
};
int main(int argc, char** argv) {
    Checks check;
    bool mutate_bind=false, mutate_table=false;
    std::filesystem::path output;
    for(int i=1; i<argc; ++i) {
        const std::string arg=argv[i];
        if(arg=="--mutate-bind") mutate_bind=true;
        else if(arg=="--mutate-table") mutate_table=true;
        else if(arg=="--out" && i+1<argc) output=argv[++i];
        else {std::cerr<<"Unknown argument\n"; return 2;}
    }
    Binary op=mutate_bind ? carry_mutant : bind;
    auto table=cosine;
    if(mutate_table) table[3]+=.05;
    check(vectors(op),"control vectors");
    const bool rejects_carry=!vectors(carry_mutant);
    auto broken=cosine; broken[3]+=.05;
    const bool rejects_table=table_error(broken)>2e-14;
    check(rejects_carry,"negative carry control");
    check(rejects_table,"negative table control");
    check(table_error(table)<=2e-14,"independent cosine reference");
    std::array<bool,65536> seen{};
    Context context(0x89AB,{2,0,3,1});
    Context ar(0x1234), br(0x5678,{1,2,3,0});
    double max_error=table_error(table);
    for(unsigned a=0; a<65536; ++a) {
        const auto q=static_cast<State>(a), b=static_cast<State>(a*109u+37u), c=static_cast<State>(a*31u+11u);
        const auto encoded=op(q,0x89AB);
        check(pack(unpack(q))==q,"pack bijection");
        check(unbind(encoded,0x89AB)==q,"fixed key recovery");
        check(!seen[encoded],"fixed key injectivity"); seen[encoded]=true;
        check(op(q,b)==op(b,q),"commutativity");
        check(op(op(q,b),c)==op(q,op(b,c)),"associativity");
        check(op(q,0)==q && op(q,unbind(0,q))==0,"identity and inverse");
        check(context.decode(context.encode(q))==q,"context bijection");
        check(context.encode(context.decode(q))==q,"context inverse both ways");
        check(unbind(op(0xCDEF,q),q)==0xCDEF,"every key recovery");
        check(op(opposite(q),0x8888)==q,"opposite involution");
        check(recover_subject(directed_bind(q,b,ar,br),b,ar,br)==q,"recover directed subject");
        check(recover_object(directed_bind(q,b,ar,br),q,ar,br)==b,"recover directed object");
        const double e=std::abs(phase_similarity(q,b)-reference::similarity(q,b));
        max_error=std::max(max_error,e);
        check(e<=2e-14,"independent similarity reference");
        check(std::abs(phase_similarity(q,opposite(q))+1.)<=2e-14,"opposite phase similarity");
    }
    check(std::all_of(seen.begin(),seen.end(),[](bool b){return b;}),"fixed key surjectivity / closure");
    for(unsigned a=0; a<16; ++a) for(unsigned b=0; b<16; ++b) {
        auto z=reference::phi(a)*reference::phi(b);
        double e=std::abs(z-reference::phi((a+b)%16));
        max_error=std::max(max_error,e);
        check(e<=2e-14,"phase multiplication identity float64");
        check(std::abs(sine[a]-reference::phi(a).imag())<=2e-14,"independent sine reference");
        for(unsigned c=0; c<16; ++c) for(unsigned lane=0; lane<4; ++lane) {
            const auto x=static_cast<State>(a<<(4*lane)), y=static_cast<State>(b<<(4*lane)), w=static_cast<State>(c<<(4*lane));
            check(op(x,y)==static_cast<State>(((a+b)%16)<<(4*lane)),"coordinate closure and no carries");
            check(op(op(x,y),w)==op(x,op(y,w)),"exhaustive coordinate associativity");
        }
    }
    Coordinates p{0,1,2,3}; unsigned permutations=0;
    do {
        Context ctx(0xFEDC,p);
        for(unsigned q=0; q<65536; ++q) check(ctx.decode(ctx.encode(static_cast<State>(q)))==q,"all 24 permutations");
        ++permutations;
    } while(std::next_permutation(p.begin(),p.end()));
    check(permutations==24,"permutation count");
    bool bad=false;
    try { Context invalid(0,{0,0,2,3}); } catch(const std::invalid_argument&) {bad=true;}
    check(bad,"reject nonbijection");
    bad=false; try { Context invalid(0,{0,1,2,4}); } catch(const std::invalid_argument&) {bad=true;}
    check(bad,"reject out of range permutation");
    check(directed_bind(0x1234,0xABCE,ar,br)!=directed_bind(0xABCE,0x1234,ar,br),"directed example differs");
    check(directed_bind(0x1234,0xABCD,ar,br)==directed_bind(0xABCD,0x1234,ar,br),"constant-difference reversal collision");
    check(directed_bind(0x0000,0x1111,ar,br)==directed_bind(0x1111,0x0000,ar,br),"unequal reversal collision disclosed");
    EvidenceAccumulator empty, conflict;
    const auto before=empty.result();
    check(before.total_strength==0 && before.event_count==0 && before.defined_mask==0,"absence");
    check(conflict.accumulate({0x1234,100.,7,101}),"first evidence");
    check(conflict.accumulate({opposite(0x1234),100.,8,102}),"opposite evidence");
    auto r=conflict.result();
    check(r.total_strength==200. && r.conflict_strength==200. && r.event_count==2 &&
          r.unique_sources==2 && r.defined_mask==0,"conflict distinct from absence");
    check(conflict.events()[1].cause_id==102 && conflict.events()[0].phase==0x1234,"complete provenance");
    check(conflict.accumulate({0x1234,50.,7,103}),"unbalanced evidence");
    r=conflict.result();
    check(r.quantized_phase==0x1234 && r.defined_mask==15 && r.total_strength==250. &&
          std::abs(r.conflict_strength-200.)<1e-12 && r.unique_sources==2,"unbalanced conflict");
    check(!conflict.accumulate({0,-1.,1,1}) && !conflict.accumulate({0,0.,1,1}) &&
          !conflict.accumulate({0,std::numeric_limits<double>::infinity(),1,1}) &&
          !conflict.accumulate({0,std::numeric_limits<double>::quiet_NaN(),1,1}),"invalid weights");
    check(conflict.events().size()==3,"invalid event atomic rejection");
    EvidenceAccumulator full;
    for(unsigned i=0;i<64;++i) check(full.accumulate({static_cast<State>(i),1.,i,i+100}),"capacity insertion");
    check(!full.accumulate({0,1.,99,99}) && full.events().size()==64,"capacity atomic rejection");
    EvidenceAccumulator large;
    check(large.accumulate({0,std::numeric_limits<double>::max(),1,1}),"large finite strength");
    check(!large.accumulate({0,std::numeric_limits<double>::max(),2,2}),"strength overflow rejection");
    const auto allocation_before=allocation::count();
    std::uint64_t checksum=0;
    for(unsigned q=0;q<65536;++q) checksum+=context.decode(context.encode(op(static_cast<State>(q),0x1234)));
    const auto hot_allocations=allocation::count()-allocation_before;
    check(hot_allocations==0 && checksum!=0,"integer hot path allocations");
    std::cout<<"ALGEBRA "<<(check.failed?"FAIL":"PASS")<<"; assertions="<<check.total<<" failures="<<check.failed
             <<" max_float64_error="<<max_error<<" hot_allocations="<<hot_allocations<<'\n';
    if(!output.empty()) {
        std::filesystem::create_directories(output);
        std::ofstream json(output/"math.json");
        json.precision(17);
        json<<"{\"algebra\":\""<<(check.failed?"FAIL":"PASS")<<"\",\"assertions\":"<<check.total
            <<",\"failures\":"<<check.failed<<",\"fixed_key\":\"0x89AB\",\"exhaustive_states\":65536,\"permutations\":"<<permutations
            <<",\"negative_carry_detected\":"<<(rejects_carry?"true":"false")<<",\"negative_table_detected\":"<<(rejects_table?"true":"false")
            <<",\"max_float64_error\":"<<max_error<<",\"tolerance\":2e-14,\"hot_allocations\":"<<hot_allocations<<"}\n";
        if(!json) return 2;
    }
    return check.failed ? 1 : 0;
}
