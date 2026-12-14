#ifndef PMR_SIGNALCONNECTION_H
#define PMR_SIGNALCONNECTION_H

namespace sbi {
class SignalConnectionBase;
class SignalBase
{
public:
    virtual ~SignalBase() {}
    virtual void Release(SignalConnectionBase* connection) = 0;
};
class SignalConnectionBase
{
public:
    virtual ~SignalConnectionBase() {}
    virtual void Track(SignalBase* signal, void* slot) = 0;
    virtual void Reset() = 0;
    virtual void Release() = 0;
    virtual bool IsValid() const = 0;
    virtual void* GetSlot() = 0;
};
class SignalConnection : public SignalConnectionBase
{
public:
    SignalConnection() { m_signal = 0; m_slot = 0; }
    virtual ~SignalConnection() { Reset(); }
    virtual void Track(SignalBase* signal, void* slot)
    {
        Reset();
        m_signal = signal;
        m_slot = slot;
    }
    virtual void Reset()
    {
        if (IsValid())
            m_signal->Release(this);
        m_signal = 0;
        m_slot = 0;
    }
    virtual void Release() { m_signal = 0; m_slot = 0; }
    virtual bool IsValid() const { return m_signal != 0; }
    virtual void* GetSlot() { return m_slot; }
    SignalBase* m_signal;
    void* m_slot;
};
template <class Slot> class Signal : public SignalBase
{
public:
    virtual bool Connect(SignalConnectionBase* connection, Slot* slot) = 0;
};
template <class Slot> class SingleSlotSignal : public Signal<Slot>
{
public:
    SingleSlotSignal() : m_connection(0) {}
    virtual ~SingleSlotSignal();
    virtual void Release(SignalConnectionBase* connection)
    {
        if (m_connection == connection)
            m_connection = 0;
    }
    virtual bool Connect(SignalConnectionBase* connection, Slot* slot);
    SignalConnectionBase* m_connection;
};
template <class Slot> SingleSlotSignal<Slot>::~SingleSlotSignal()
{
    if (m_connection)
        m_connection->Release();
}
template <class Slot> bool SingleSlotSignal<Slot>::Connect(SignalConnectionBase* connection, Slot* slot)
{
    if (m_connection)
        return false;
    m_connection = connection;
    connection->Track(this, slot);
    return true;
}

namespace net {
class SignalConnection;
class Signal
{
public:
    virtual ~Signal();
    virtual void Release(SignalConnection* connection) = 0;
};
class SignalConnection
{
public:
    virtual ~SignalConnection() {}
    virtual void Track(Signal* signal, void* slot) = 0;
    virtual void Release() = 0;
    virtual void* GetSlot() = 0;
};
}
}

class NetSignalConnection : public sbi::net::SignalConnection
{
public:
    NetSignalConnection() { m_signal = 0; m_slot = 0; }
    virtual ~NetSignalConnection() { Disconnect(); }
    virtual void Track(sbi::net::Signal* signal, void* slot)
    {
        if (m_signal)
            m_signal->Release(this);
        m_signal = signal;
        m_slot = slot;
    }
    virtual void Release() { m_signal = 0; m_slot = 0; }
    virtual void* GetSlot() { return m_slot; }
    void Disconnect()
    {
        if (m_signal)
            m_signal->Release(this);
        m_signal = 0;
        m_slot = 0;
    }
    sbi::net::Signal* m_signal;
    void* m_slot;
};

#endif
