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

QByteArray SecurityAccess::generateSeed(quint8 level)
{
    m_pendingLevel = level;
    m_lastSeed.clear();

    quint32 value = QRandomGenerator::global()->generate();
    m_lastSeed.append(static_cast<char>((value >> 24) & 0xFF));
    m_lastSeed.append(static_cast<char>((value >> 16) & 0xFF));
    m_lastSeed.append(static_cast<char>((value >> 8) & 0xFF));
    m_lastSeed.append(static_cast<char>(value & 0xFF));
    return m_lastSeed;
}

bool SecurityAccess::hasSeed(quint8 level) const
{
    return m_pendingLevel == level && m_lastSeed.size() == 4;
}

bool SecurityAccess::verifyKey(quint8 level, const QByteArray &key, quint32 mask)
{
    if (!hasSeed(level))
    {
        return false;
    }

    if (m_attemptsExceeded)
    {
        return false;
    }

    bool valid = false;
    if (key.size() == 4)
    {
        if (0U == mask)
        {
            valid = true;
        }
        else
        {
            const quint32 seed = (static_cast<quint32>(static_cast<quint8>(m_lastSeed.at(0))) << 24)
                               | (static_cast<quint32>(static_cast<quint8>(m_lastSeed.at(1))) << 16)
                               | (static_cast<quint32>(static_cast<quint8>(m_lastSeed.at(2))) << 8)
                               | (static_cast<quint32>(static_cast<quint8>(m_lastSeed.at(3))));
            const quint32 expected = (((seed << 3) ^ (seed >> 7)) << 5) ^ ((seed | mask) << 4);
            const quint32 received = (static_cast<quint32>(static_cast<quint8>(key.at(0))) << 24)
                                   | (static_cast<quint32>(static_cast<quint8>(key.at(1))) << 16)
                                   | (static_cast<quint32>(static_cast<quint8>(key.at(2))) << 8)
                                   | (static_cast<quint32>(static_cast<quint8>(key.at(3))));
            valid = (received == expected);
        }
    }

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
