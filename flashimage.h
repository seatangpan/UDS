#ifndef FLASHIMAGE_H
#define FLASHIMAGE_H

#include <QByteArray>
#include <QMap>
#include <QPair>
#include <QVector>

// 模拟 ECU 的 Flash 镜像：按地址写入，段内容以稀疏块保存在内存
class FlashImage
{
public:
    FlashImage() = default;

    // 重置镜像（清空稀疏块）
    void open();

    // 按地址范围擦除（清除相交稀疏块并登记已擦除区间）
    bool eraseRange(quint32 address, quint32 length);

    // 按地址写入（追加/覆盖对应稀疏块）
    bool write(quint32 address, const QByteArray &data);

    // 地址范围是否处于已擦除状态
    bool isErased(quint32 address, quint32 length) const;

    bool contains(quint32 address, quint32 length) const;

    quint32 getWrittenBytes() const { return m_writtenBytes; }
    QByteArray flatten() const;

private:
    void markErased(quint32 address, quint32 length);

    // 稀疏存储：key=块起始地址，value=该块字节。支持 hex 中多段不连续地址。
    QMap<quint32, QByteArray> m_sparse;
    quint32 m_writtenBytes = 0;
    QVector<QPair<quint32, quint32> > m_erasedRanges;
};

#endif // FLASHIMAGE_H
