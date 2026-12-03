#include "securityaccess.h"
#include <QRandomGenerator>

#define SECURITY_MAX_ATTEMPTS 3

SecurityAccess::SecurityAccess()
{
    reset();
}

void SecurityAccess::reset()
{
    m_lastSeed.clear();
    m_pendingLevel = 0;
    m_unlockedLevel = 0;
    m_failedAttempts = 0;
    m_attemptsExceeded = false;
}

QByteArray SecurityAccess::generateSeed(quint8 level, quint8 size)
{
    m_pendingLevel = level;
    m_lastSeed.clear();

    quint32 value = QRandomGenerator::global()->generate();
    for (int i = 0; i < size; i++)
    {
        m_lastSeed.append(static_cast<char>((value >> (8 * (size - 1 - i))) & 0xFF));
    }
    return m_lastSeed;
}

bool SecurityAccess::hasSeed(quint8 level, quint8 size) const
{
    return m_pendingLevel == level && m_lastSeed.size() == size;
}

bool SecurityAccess::verifyKey(quint8 level, const QByteArray &key, quint8 size)
{
    if (!hasSeed(level, size))
    {
        return false;
    }

    if (m_attemptsExceeded)
    {
        return false;
    }

    bool valid = (key.size() == size);

    if (valid)
    {
        m_unlockedLevel = level;
        m_failedAttempts = 0;
        m_lastSeed.clear();
    }
    else
    {
        m_failedAttempts++;
        if (m_failedAttempts >= SECURITY_MAX_ATTEMPTS)
        {
            m_attemptsExceeded = true;
        }
    }

    return valid;
}
