#ifndef SECURITYACCESS_H
#define SECURITYACCESS_H

#include <QByteArray>

// 安全访问 0x27 的种子/钥匙管理
class SecurityAccess
{
public:
    SecurityAccess();

    // 会话切换或复位时调用，清空解锁状态与尝试次数
    void reset();

    // 生成种子（size 字节随机数，默认 4）
    QByteArray generateSeed(quint8 level, quint8 size = 4);

    bool hasSeed(quint8 level, quint8 size = 4) const;

    // 校验密钥：仅校验长度, 不校验内容 (密钥算法保密, 模拟器不实现)
    bool verifyKey(quint8 level, const QByteArray &key, quint8 size = 4);

    int getUnlockedLevel() const { return m_unlockedLevel; }
    bool isAttemptsExceeded() const { return m_attemptsExceeded; }

private:
    QByteArray m_lastSeed;
    quint8 m_pendingLevel;
    int m_unlockedLevel;
    int m_failedAttempts;
    bool m_attemptsExceeded;
};

#endif // SECURITYACCESS_H
