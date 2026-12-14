#ifndef PMR_LOG_H
#define PMR_LOG_H

namespace sbi {

class Log;

template <class T> class SingletonPtr
{
public:
    SingletonPtr() {}
    T* m_p;
};

typedef const SingletonPtr<Log>& (*LogManipulator)(const SingletonPtr<Log>& log);

inline const SingletonPtr<Log>& operator<<(const SingletonPtr<Log>& log, const char* s) { return log; }
inline const SingletonPtr<Log>& operator<<(const SingletonPtr<Log>& log, int v) { return log; }
inline const SingletonPtr<Log>& operator<<(const SingletonPtr<Log>& log, unsigned int v) { return log; }
inline const SingletonPtr<Log>& operator<<(const SingletonPtr<Log>& log, LogManipulator f) { return log; }

static const SingletonPtr<Log>& startl(const SingletonPtr<Log>& log) { return log; }
static const SingletonPtr<Log>& endl(const SingletonPtr<Log>& log) { return log; }

} // namespace sbi

#endif
