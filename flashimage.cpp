#include "flashimage.h"

void FlashImage::open()
{
    m_sparse.clear();
    m_writtenBytes = 0;
    m_erasedRanges.clear();
}

bool FlashImage::contains(quint32 address, quint32 length) const
{
    Q_UNUSED(address);
    return length != 0;
}

bool FlashImage::eraseRange(quint32 address, quint32 length)
{
    if (length == 0)
    {
        return false;
    }

    const quint32 end = address + length;
    for (auto it = m_sparse.begin(); it != m_sparse.end(); )
    {
        const quint32 s = it.key();
        const quint32 e = s + static_cast<quint32>(it.value().size());
        if (s < end && e > address)
        {
            it = m_sparse.erase(it);
        }
        else
        {
            ++it;
        }
    }
    markErased(address, length);
    return true;
}

bool FlashImage::write(quint32 address, const QByteArray &data)
{
    if (data.isEmpty())
    {
        return false;
    }

    m_sparse.insert(address, data);
    m_writtenBytes += static_cast<quint32>(data.size());
    return true;
}

bool FlashImage::isErased(quint32 address, quint32 length) const
{
    if (length == 0)
    {
        return true;
    }

    const quint64 end = static_cast<quint64>(address) + length;
    for (int i = 0; i < m_erasedRanges.size(); i++)
    {
        const quint64 rangeStart = m_erasedRanges.at(i).first;
        const quint64 rangeEnd = rangeStart + m_erasedRanges.at(i).second;
        if (address >= rangeStart && end <= rangeEnd)
        {
            return true;
        }
    }
    return false;
}

void FlashImage::markErased(quint32 address, quint32 length)
{
    if (length == 0)
    {
        return;
    }

    for (int i = 0; i < m_erasedRanges.size(); i++)
    {
        const quint64 rangeStart = m_erasedRanges.at(i).first;
        const quint64 rangeEnd = rangeStart + m_erasedRanges.at(i).second;
        if (address >= rangeStart && static_cast<quint64>(address) + length <= rangeEnd)
        {
            return;
        }
    }

    if (!m_erasedRanges.isEmpty())
    {
        QPair<quint32, quint32> &last = m_erasedRanges.last();
        if (static_cast<quint64>(last.first) + last.second == address)
        {
            last.second += length;
            return;
        }
        if (static_cast<quint64>(address) + length == last.first)
        {
            last.first = address;
            last.second += length;
            return;
        }
    }

    m_erasedRanges.append(qMakePair(address, length));
}

QByteArray FlashImage::flatten() const
{
    QByteArray all;
    for (auto it = m_sparse.constBegin(); it != m_sparse.constEnd(); ++it)
    {
        all.append(it.value());
    }
    return all;
}
