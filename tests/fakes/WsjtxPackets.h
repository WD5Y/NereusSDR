// SPDX-License-Identifier: GPL-3.0-or-later
// no-port-check: NereusSDR-original test double.
//
// Adapted from upstream tests/fakes/WsjtxPackets.h (J.J. Boyd, KG4VCF,
// AI-assisted via Anthropic Claude Code) for the WSJT-X spot-mode tests.
#pragma once

#include <QByteArray>
#include <QDataStream>
#include <QString>

#include <functional>

namespace NereusSDR::Test {

inline void putText(QDataStream& out, const QString& text)
{
    const QByteArray bytes = text.toUtf8();
    out << quint32(bytes.size());
    out.writeRawData(bytes.constData(), int(bytes.size()));
}

inline QByteArray wsjtxPacket(quint32 type, const std::function<void(QDataStream&)>& body = {},
                              quint32 schema = 3, quint32 magic = 0xadbccbda)
{
    QByteArray packet;
    QDataStream out(&packet, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::BigEndian);
    out << magic << schema << type;
    putText(out, QStringLiteral("WSJT-X"));
    if (body) { body(out); }
    return packet;
}

} // namespace NereusSDR::Test
