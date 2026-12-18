#pragma once
// Only CPU math on a private pose and immutable paint data can run here.
// The main thread owns OpenGL, hit testing, the game simulation, and the
// ordered submission of all meshes to the shadow mask and world.
struct CreaturePose {
    int type;
    AnimationState state;
    float attack;
    bool flash;
    float guardianThrow,melee,special;

    void build(Rig& rig)const{
        if(type>=ForestEnemyTypeCount)buildDesert(rig,type,state,attack,flash,special);
        else buildForestCreature(rig,type,state,attack,flash,guardianThrow,melee);
    }
};
class CreaturePreparation {
    struct Task { int key; Rig rig; CreaturePose pose; };
    std::vector<Task> tasks;
    std::mutex mutex;
    std::condition_variable work,done;
    std::vector<std::thread> workers;
    size_t next=0,count=0,pending=0;
    bool stopping=false,collecting=false;
    void run(){
        std::unique_lock<std::mutex> lock(mutex);
        for(;;){
            work.wait(lock,[&]{return stopping||next<count;});
            if(stopping)return;
            Task& t=tasks[next++];
            lock.unlock();
            t.pose.build(t.rig);
            lock.lock();
            if(!--pending)done.notify_one();
        }
    }
public:
    bool enabled=true; // Allows a serial reference render in QA.
    void init(){
        const unsigned cores=std::thread::hardware_concurrency();
        if(!workers.empty()||cores<4)return;
        tasks.reserve(32);
        try{
            const unsigned limit=cores>=8?3:cores>=6?2:1;
            for(unsigned i=0;i<limit;++i)workers.emplace_back([this]{run();});
        }catch(const std::system_error&){shutdown();}
    }
    void shutdown(){
        {std::lock_guard<std::mutex> lock(mutex);stopping=true;}
        work.notify_all();
        for(auto& worker:workers)worker.join();
        workers.clear();stopping=false;
    }
    ~CreaturePreparation(){shutdown();}
    void begin(){collecting=enabled&&!workers.empty();}
    bool queue(int key,Rig& rig,const CreaturePose& pose){
        if(!collecting)return false;
        tasks.push_back({key,std::move(rig),pose});
        return true;
    }
    void dispatch(){
        collecting=false;
        if(tasks.empty())return;
        // The vector is now stable until all workers have completed.
        {std::lock_guard<std::mutex> lock(mutex);next=0;count=pending=tasks.size();}
        work.notify_all();
    }
    void finish(){
        if(tasks.empty())return;
        {
            std::unique_lock<std::mutex> lock(mutex);
            // After preparing the hero, help finish any remaining poses.
            while(next<count){
                Task& t=tasks[next++];
                lock.unlock();
                t.pose.build(t.rig);
                lock.lock();
                --pending;
            }
            done.wait(lock,[&]{return pending==0;});
        }
        // Opaque shadow coverage is a MAX union. Keep the
        // original enemy order, regardless of which worker finished first.
        for(auto& t:tasks){
            t.rig.drawShadow();
            frameRigs.emplace_back(t.key,std::move(t.rig));
        }
        tasks.clear();
    }
};
inline CreaturePreparation creaturePreparation;
