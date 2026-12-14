#ifndef PMR_NETWORKPROCESSSLOT_H
#define PMR_NETWORKPROCESSSLOT_H
class NetworkProcessSlot
{
public:
    virtual ~NetworkProcessSlot() {}
    virtual void OnRemoteConnect(int player) = 0;
    virtual void OnRemoteDisconnect(int player) = 0;
    virtual void OnForceShutdown() = 0;
};

#endif
