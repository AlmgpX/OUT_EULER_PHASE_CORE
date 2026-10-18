// Copyright (c) 2026 Alex Merqury. See LICENSE.
#include "memory.hpp"
#include "fiber.hpp"
#include "allocation_counter.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
using namespace mdpv;
namespace {
void check(bool value,const char* why){if(!value)throw std::runtime_error(why);}
void tests(const std::filesystem::path& dir){
    std::ofstream out(dir/"memory_tasks.csv");out<<"method,task,before_score,after_score,accepted,contributions,positive,negative,cancellation,contradiction,loss,bytes,trust_changes\n";
    for(unsigned mode=0;mode<7;++mode){CompositionalMemory memory{MemoryMode(mode)};Episode e{1,0,0,1,0,2,0,1,true};
        check(memory.state().contributions==0&&!memory.query().accepted,"absence");memory.receive(e);const auto before=memory.score(e);
        e.root=2;e.polarity=-1;memory.receive(e);const auto after=memory.score(e);
        check(memory.state().contributions==2&&memory.state().positive==1&&memory.state().negative==1&&memory.state().contradiction,"opposing evidence distinct from absence");
        if(mode==0||mode==1||mode==2||mode==6)check(memory.state().cancellation,"exact cancellation");
        check(std::abs(after)<.0001,"opposite sum zero");
        out<<memory_names[mode]<<",cancellation,"<<before<<','<<after<<','<<memory.query().accepted<<",2,1,1,"<<memory.state().cancellation<<",1,"<<memory.state().loss<<','<<memory.bytes()<<','<<memory.trust_changes()<<'\n';
        CompositionalMemory decay{MemoryMode(mode)};e.root=3;e.polarity=1;decay.receive(e);const auto strong=decay.score(e);decay.advance(120);const auto weak=decay.score(e);
        check(std::abs(weak-strong*.5)<.0001,"explicit dyadic forgetting");decay.advance(600);check(!decay.query().accepted&&decay.expired()==1,"expiry distinct from overflow");
        out<<memory_names[mode]<<",forgetting,"<<strong<<','<<weak<<",0,0,0,0,0,0,0,"<<decay.bytes()<<",0\n";
        CompositionalMemory novel{MemoryMode(mode)};e.root=4;e.object=1;novel.receive(e);Episode context=e;context.object=3;auto unseen=novel.query_context(context);
        out<<memory_names[mode]<<",unseen_object,"<<novel.score(e)<<','<<unseen.score<<','<<unseen.accepted<<",1,1,0,0,0,0,"<<novel.bytes()<<",0\n";
        // Shared social learning rule: a delivered retraction lowers the speaker's reliability.
        CompositionalMemory trust{MemoryMode(mode)};e.direct=false;e.root=5;e.polarity=1;trust.receive(e);const auto old=trust.trust(2);e.root=6;e.polarity=-1;trust.receive(e);
        check(trust.trust(2)==old-1,"source retraction feedback");
        out<<memory_names[mode]<<",trust_update,"<<old<<','<<trust.trust(2)<<",0,2,1,1,"<<trust.state().cancellation<<",1,0,"<<trust.bytes()<<','<<trust.trust_changes()<<'\n';
        auto invalid=e;invalid.root=7;invalid.source=24;check(!trust.receive(invalid)&&trust.state().loss,"invalid input explicit loss");
        if(mode==0||mode==1||mode==2||mode==6){CompositionalMemory overflow{MemoryMode(mode)};e.root=8;e.direct=true;e.polarity=1;overflow.receive(e);const auto saved=overflow.score(e);
            check(!overflow.rescale_exact(-30)&&overflow.state().loss&&overflow.score(e)==saved,"actual coefficient overflow rejects without changing evidence");
            out<<memory_names[mode]<<",overflow,"<<saved<<','<<overflow.score(e)<<",0,1,1,0,0,0,1,"<<overflow.bytes()<<",0\n";}
    }
}
void interference(const std::filesystem::path& dir){
    std::ofstream out(dir/"interference.csv");out<<"seed,load,method,queries,exact_target,accepted,correct_accept,false_accept,abstained,unseen_accept,bytes,dropped\n";
    // Frozen generated corpus, no fitting. Oracle is outside the memory object.
    for(unsigned seed=36001;seed<=36016;++seed)for(unsigned load:{8u,32u,64u,128u}){
        std::vector<Episode> stream;stream.reserve(load);
        for(unsigned i=0;i<load;++i){const auto h=mix(seed+i*769);stream.push_back({i+1,0,std::uint16_t(i%8),std::uint16_t((h>>4)%8),std::uint16_t((h>>9)%4),std::uint16_t((h>>15)%8),std::uint8_t((h>>18)%2),1,i%3==0});}
        for(unsigned mode=0;mode<7;++mode){CompositionalMemory memory{MemoryMode(mode)};for(auto e:stream)memory.receive(e);
            unsigned target=0,accepted=0,correct=0,wrong=0,abstain=0,unseen=0;
            for(unsigned q=0;q<16;++q){Episode context{};context.object=std::uint16_t(q%8);context.place=std::uint16_t(q/8);
                std::array<double,16> evidence{};for(const auto&e:stream)if(e.object==context.object&&e.place==context.place)evidence[e.subject*2+e.action]+=e.direct?2.:1.;
                const auto best=std::max_element(evidence.begin(),evidence.end());auto sorted=evidence;std::sort(sorted.begin(),sorted.end());const bool unique=*best>0 && sorted[15]-sorted[14]>.1;target+=unique;
                auto r=memory.query_context(context);accepted+=r.accepted;correct+=r.accepted&&unique&&unsigned(r.event.subject*2+r.event.action)==unsigned(best-evidence.begin());wrong+=r.accepted&&(!unique||unsigned(r.event.subject*2+r.event.action)!=unsigned(best-evidence.begin()));abstain+=!r.accepted;
                context.object=20;unseen+=memory.query_context(context).accepted;
            }
            out<<seed<<','<<load<<','<<memory_names[mode]<<",16,"<<target<<','<<accepted<<','<<correct<<','<<wrong<<','<<abstain<<','<<unseen<<','<<memory.bytes()<<','<<memory.dropped()<<'\n';
        }
        std::cout<<"interference seed="<<seed<<" load="<<load<<" completed\n";
    }
}
struct Hook final:fiber::MemoryHook {
    std::vector<CompositionalMemory> memory;
    std::ofstream trace;
    std::uint64_t observed=0,queries=0,accepted=0,decisions=0,changed=0,truth_count=0,new_calls=0,stores_new=0;
    std::uint64_t physical_hash=1469598103934665603ull,input_hash=1469598103934665603ull,decision_hash=1469598103934665603ull;
    double query_ns=0,store_ns=0;
    Hook(MemoryMode m,const std::filesystem::path& path):trace(path){memory.reserve(24);for(unsigned i=0;i<24;++i)memory.emplace_back(m);
        trace<<"tick,npc,raw_danger,used_danger,accepted,subject,object,action,score,decision,shadow\n";}
    static void hash(std::uint64_t& h,std::uint64_t value){h=(h^value)*1099511628211ull;}
    void begin(std::uint32_t tick)override{for(auto& m:memory)m.advance(tick);}
    bool accepts(std::size_t id,std::uint32_t tick,unsigned cadence)override{return (tick+id)%cadence==0;}
    void truth(const fiber::MemoryEvent&e)override{++truth_count;hash(physical_hash,e.root);hash(physical_hash,e.subject);hash(physical_hash,e.action);}
    void perceive(std::size_t id,const fiber::MemoryEvent&e,std::uint32_t received)override{
        if(e.action>1)return;++observed;hash(input_hash,id);hash(input_hash,e.root);hash(input_hash,e.subject);hash(input_hash,e.object);hash(input_hash,std::uint16_t(e.polarity));
        Episode event{e.root,e.tick,e.subject,e.object,std::uint16_t((unsigned(std::max(0.f,e.at.x))/16+31*(unsigned(std::max(0.f,e.at.y))/16))%64),e.source,std::uint8_t(e.action),std::int8_t(e.polarity),e.direct};
        memory[id].advance(received);const auto start=std::chrono::steady_clock::now();auto count=allocation::count();memory[id].receive(event);stores_new+=allocation::count()-count;store_ns+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
    }
    void adjust(std::size_t id,std::uint32_t tick,fiber::Vec,int,fiber::Observation& o)override{
        if((tick+id)%30)return;const auto start=std::chrono::steady_clock::now();const auto count=allocation::count();auto belief=memory[id].query();new_calls+=allocation::count()-count;
        query_ns+=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();++queries;accepted+=belief.accepted;
        if(belief.accepted){o.recalledSubject=belief.event.subject;o.recalledAction=belief.event.action;
            if(belief.event.action==0){o.danger=std::max(o.danger,.58f);o.cue=o.visible?2:1;}
            else if(o.ally>=0){o.aid=std::max(o.aid,.6f);o.cue=3;}}
    }
    void decided(std::size_t id,std::uint32_t tick,fiber::Vec,const fiber::Observation& raw,const fiber::Observation& used,const fiber::Decision& d,fiber::Vec)override{
        ++decisions;changed+=d.action!=d.without_memory;hash(decision_hash,id);hash(decision_hash,tick);hash(decision_hash,d.action);
        if(d.action!=d.without_memory||tick%120==0){auto r=memory[id].query();trace<<tick<<','<<id<<','<<raw.danger<<','<<used.danger<<','<<r.accepted<<','<<r.event.subject<<','<<r.event.object<<','<<unsigned(r.event.action)<<','<<r.score<<','<<fiber::actionName(d.action)<<','<<fiber::actionName(d.without_memory)<<'\n';}
    }
};
struct Result {std::uint64_t world,input,decision,physical,memory;};
Result run(unsigned seed,unsigned scenario,MemoryMode mode,unsigned repeat,const std::filesystem::path& folder,std::ostream& summary){
    const auto name=std::to_string(seed)+"_"+std::to_string(scenario)+"_"+memory_names[unsigned(mode)]+"_"+std::to_string(repeat);
    fiber::World world(24,seed,1);Hook hook(mode,folder/(name+"_decisions.csv"));world.memoryHook=&hook;world.memoryExperiment=true;world.lodEnabled=true;world.fullAI=false;world.mode=fiber::Mode::Overlap;world.player.hp=0;
    const auto center=world.map.sites[0].at;
    for(int y=int(center.y/2)-12;y<int(center.y/2)+12;++y)for(int x=int(center.x/2)-12;x<int(center.x/2)+12;++x)world.map.tiles[y*fiber::MapW+x]=0;
    for(unsigned i=0;i<24;++i){auto& a=world.actors[i];a.character=-1;a.team=0;a.role=i%3?fiber::Villager:fiber::Guard;a.hp=90;a.mind={};a.home=0;a.residence=0;a.homeAt=center;a.goal=center;a.activityUntil=2000;a.life=fiber::Loiter;
        world.x[i]=center.x+float(i%6)*1.1f-3;world.y[i]=center.y+float(i/6)*1.1f-2;world.vx[i]=world.vy[i]=0;}
    std::ofstream events(folder/(name+"_circumstances.csv"));events<<"tick,kind,subject,object,physical_damage\n";
    const auto start=std::chrono::steady_clock::now();
    for(unsigned t=0;t<720;++t){
        if(t==12&&scenario==0){world.actors[1].hp-=8;world.perceiveAction(0,1,0,{world.x[0],world.y[0]});events<<t<<",scripted_harm,0,1,8\n";}
        if(t==15||t==75||t==210||t==330){const auto subject=std::uint16_t(t==330?4:0),object=std::uint16_t(t==330?3:1);const int polarity=t==75?-1:1;
            world.announce(2,subject,object,0,0xC0000000u|mix(t+seed),t==210?15:t,{center.x,center.y},std::int16_t(polarity));events<<t<<",claim_"<<polarity<<','<<subject<<','<<object<<",0\n";}
        world.step();check(world.valid(),"authoritative native world validity");
    }
    const auto wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();std::size_t bytes=0;std::uint64_t dropped=0,expired=0,trust=0;
    std::uint64_t memory_hash=1469598103934665603ull;
    for(auto& m:hook.memory){bytes+=m.bytes();dropped+=m.dropped();expired+=m.expired();trust+=m.trust_changes();Hook::hash(memory_hash,m.digest());}
    summary<<seed<<','<<scenario<<','<<memory_names[unsigned(mode)]<<','<<repeat<<",24,720,"<<hook.memory[0].dimensions()<<','<<bytes<<','<<world.bytes()<<','<<hook.observed<<','<<hook.queries<<','<<hook.accepted<<','<<hook.decisions<<','<<hook.changed<<','<<dropped<<','<<expired<<','<<trust<<','<<hook.query_ns<<','<<hook.store_ns<<','<<hook.new_calls<<','<<hook.stores_new<<','<<wall<<','<<world.digest()<<','<<hook.input_hash<<','<<hook.decision_hash<<','<<hook.physical_hash<<','<<memory_hash<<'\n';
    std::cout<<name<<" decisions="<<hook.decisions<<" changes="<<hook.changed<<" seconds="<<wall<<'\n';
    return {world.digest(),hook.input_hash,hook.decision_hash,hook.physical_hash,memory_hash};
}
}
int main(int argc,char**argv){try{
    if(argc<2)throw std::runtime_error("OUTPUT [--tests-only]");const std::filesystem::path folder(argv[1]);std::filesystem::create_directories(folder);tests(folder);
    if(argc>2){std::cout<<"memory state tests passed\n";return 0;}
    interference(folder);
    std::ofstream summary(folder/"game_memory.csv");summary<<"seed,scenario,method,repeat,population,ticks,dimensions,model_bytes,world_bytes,observed,queries,accepted,decisions,action_changes,dropped,expired,trust_changes,query_ns,store_ns,query_new,store_new,wall_seconds,world_digest,input_hash,decision_hash,physical_hash,memory_digest\n";
    for(unsigned seed:{34001u,34002u})for(unsigned scenario=0;scenario<2;++scenario)for(unsigned mode=0;mode<7;++mode){auto a=run(seed,scenario,MemoryMode(mode),0,folder,summary);
        if(seed==34001&&scenario==0){auto b=run(seed,scenario,MemoryMode(mode),1,folder,summary);check(a.world==b.world&&a.input==b.input&&a.decision==b.decision&&a.physical==b.physical&&a.memory==b.memory,"native replay");}}
    std::cout<<"C: 28 primary small-world runs + 7 independent replays completed\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
