#pragma once
#include "config.h"
#include "covers.h"
#include <UIAutomation.h>
#include <wrl/client.h>
#include <atomic>
namespace sl {
struct Location {
    HWND handle=nullptr;
    RECT outer{},frame{};
    int app=-1;
    float dpi=1;
    ULONGLONG seen=0;
    bool calibrated=false;
    Covers covers;
    bool valid(RECT &current) const;
};
Str serializeMark(RECT host,RECT pick,float zoom);
bool restoreMark(const Str& data,RECT host,float zoom,RECT& pick);

struct Finder {
    template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
    using Node=Ptr<IUIAutomationElement>;
    Ptr<IUIAutomation> api;
    Ptr<IUIAutomationTreeWalker> walker;
    Ptr<IUIAutomationCondition> controls,group,expanded,menuTypes;
    Ptr<IUIAutomationCacheRequest> geometry;
    std::vector<Node> sheets;
    bool previouslyOpen=false;
    ULONGLONG inspectAt=0,probedAt=0,eventSeen=0;
    HWND last=nullptr;
    Node parent;
    ULONGLONG retryAfter=0,expires=0;
    bool start();
    void clear();
    void discover(HWND h,int id,float dpi);
    void checkCovers(Location& loc);
    Location read(HWND h,int id,const Str& manual);
};

void startWorker();
void stopWorker();
void setPolicy(const Profile &p,bool calibrating);
Location location();
void ping();
void popupChanged();
}
