// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 J.J. Boyd (KG4VCF)
#include "gui/applets/AudioChainDialog.h"

#include "core/AudioEngine.h"
#include "core/AppSettings.h"
#include "core/RxChannel.h"
#include "core/TxChannel.h"
#include "core/WdspTypes.h"
#include "models/RadioModel.h"
#include "models/RxEqModel.h"
#include "models/SliceModel.h"
#include "models/TransmitModel.h"

#include <QCheckBox>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace NereusSDR {

namespace {

QLabel* detailLabel(QWidget* parent)
{
    auto* label = new QLabel(parent);
    label->setStyleSheet(QStringLiteral("color: #8fa8c0; font-size: 10px;"));
    return label;
}

QLabel* readingLabel(QWidget* parent)
{
    auto* label = new QLabel(QStringLiteral("—"), parent);
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    label->setMinimumWidth(74);
    label->setStyleSheet(QStringLiteral("color: #c8d8e8; font-family: Consolas;"));
    return label;
}

// Attack preset for the RX/TX audio guard: how fast it steps down 1 dB once
// the signal is hot. Stored as a short string for the applet poll.
QComboBox* addGuardAttackCombo(QHBoxLayout* row, QWidget* parent,
                               const QString& key, QCheckBox* guard)
{
    row->addSpacing(8);
    auto* label = new QLabel(QObject::tr("Attack"), parent);
    label->setStyleSheet(QStringLiteral("color: #8fa8c0; font-size: 10px;"));
    row->addWidget(label);

    auto* combo = new QComboBox(parent);
    combo->setAccessibleName(QObject::tr("Guard attack"));
    combo->addItem(QObject::tr("Fast 100 ms"), QStringLiteral("fast"));
    combo->addItem(QObject::tr("Normal 250 ms"), QStringLiteral("normal"));
    combo->addItem(QObject::tr("Slow 500 ms"), QStringLiteral("slow"));
    const QString value = AppSettings::instance()
        .value(key, QStringLiteral("normal")).toString().trimmed().toLower();
    int index = combo->findData(value);
    if (index < 0) { index = 1; }
    combo->setCurrentIndex(index);
    combo->setToolTip(QObject::tr(
        "How fast the guard steps down 1 dB after the signal goes hot: "
        "Fast 100 ms, Normal 250 ms, Slow 500 ms. A step is always confirmed "
        "by hot polls first."));
    QObject::connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                     parent, [key, combo](int) {
        AppSettings& s = AppSettings::instance();
        s.setValue(key, combo->currentData().toString());
        s.save();
    });
    combo->setEnabled(guard->isChecked());
    QObject::connect(guard, &QCheckBox::toggled, combo, &QWidget::setEnabled);
    row->addWidget(combo);
    return combo;
}

// Release preset for the RX/TX audio guard. It is stored as a short string
// so the applet polls it without extra parsing.
QComboBox* addGuardReleaseCombo(QHBoxLayout* row, QWidget* parent,
                                const QString& key, QCheckBox* guard)
{
    row->addSpacing(8);
    auto* label = new QLabel(QObject::tr("Release"), parent);
    label->setStyleSheet(QStringLiteral("color: #8fa8c0; font-size: 10px;"));
    row->addWidget(label);

    auto* combo = new QComboBox(parent);
    combo->setAccessibleName(QObject::tr("Guard release"));
    combo->addItem(QObject::tr("Fast 1 s"), QStringLiteral("fast"));
    combo->addItem(QObject::tr("Normal 3 s"), QStringLiteral("normal"));
    combo->addItem(QObject::tr("Slow 10 s"), QStringLiteral("slow"));
    combo->addItem(QObject::tr("Hold (Reset only)"), QStringLiteral("hold"));
    const QString value = AppSettings::instance()
        .value(key, QStringLiteral("normal")).toString().trimmed().toLower();
    int index = combo->findData(value);
    if (index < 0) { index = 1; }
    combo->setCurrentIndex(index);
    combo->setToolTip(QObject::tr(
        "How long the guard waits for a genuinely weaker signal before "
        "recovering, then how fast it walks back: Fast 1 s/2 dB per s, "
        "Normal 3 s/1 dB per s, Slow 10 s/0.5 dB per s, Hold = Reset only. "
        "TX waits at least 10 s while keyed so speech gaps do not pump."));
    QObject::connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                     parent, [key, combo](int) {
        AppSettings& s = AppSettings::instance();
        s.setValue(key, combo->currentData().toString());
        s.save();
    });
    combo->setEnabled(guard->isChecked());
    QObject::connect(guard, &QCheckBox::toggled, combo, &QWidget::setEnabled);
    row->addWidget(combo);
    return combo;
}

} // namespace

AudioChainDialog* AudioChainDialog::instance(RadioModel* model, Path path,
                                             QWidget* parent)
{
    static QPointer<AudioChainDialog> rxDialog;
    static QPointer<AudioChainDialog> txDialog;
    QPointer<AudioChainDialog>& slot = path == Path::Tx ? txDialog : rxDialog;
    if (!slot) {
        slot = new AudioChainDialog(model, path, parent);
        slot->setAttribute(Qt::WA_DeleteOnClose, false);
    }
    slot->m_model = model;
    slot->show();
    slot->raise();
    slot->activateWindow();
    return slot;
}

AudioChainDialog::AudioChainDialog(RadioModel* model, Path path, QWidget* parent)
    : QDialog(parent), m_model(model), m_path(path)
{
    setWindowTitle(path == Path::Tx ? tr("TX Audio Chain") : tr("RX Audio Chain"));
    setModal(false);
    resize(580, 440);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(10, 10, 10, 10);
    outer->setSpacing(6);

    auto* title = new QLabel(path == Path::Tx
                                 ? tr("Transmit audio — signal order")
                                 : tr("Receive audio — signal order"),
                             this);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    title->setFont(titleFont);
    outer->addWidget(title);

    m_note = new QLabel(this);
    m_note->setWordWrap(true);
    m_note->setStyleSheet(QStringLiteral("color: #8fa8c0; font-size: 10px;"));
    m_note->setText(path == Path::Tx
        ? tr("Meters read the WDSP TX chain. Level meters show the signal at each "
             "stage; the applet's LEV/CFC/ALC badges show gain reduction (GR). "
             "Mic gain, EQ, CFC, PROC and leveler adjust on their existing "
             "controls. ALC and the bandpass are always in line.")
        : tr("Meters read the selected receiver. RX EQ placement (pre/post-AGC) "
             "and the active NR stage's position are set in Placement; defaults "
             "keep the Nereus order. AF and master volume are the last two stages."));
    outer->addWidget(m_note);

    if (path == Path::Tx) {
        auto* guardRow = new QHBoxLayout;
        m_driveGuard = new QCheckBox(tr("Drive guard (trim input on overdrive)"), this);
        m_driveGuard->setChecked(
            AppSettings::instance().value(QStringLiteral("tx/driveGuard"),
                                          QStringLiteral("True")).toString()
            != QStringLiteral("False"));
        m_driveGuard->setToolTip(tr("Slow input ALC: reduces the mic/panel drive "
                                    "when the mic is hot, the output clips, or the "
                                    "ALC is pinned. Only attenuates; the saved mic "
                                    "gain and the EQ/CFC/PROC settings are untouched."));
        connect(m_driveGuard, &QCheckBox::toggled, this, [](bool on) {
            AppSettings& s = AppSettings::instance();
            s.setValue(QStringLiteral("tx/driveGuard"),
                       on ? QStringLiteral("True") : QStringLiteral("False"));
            s.save();
        });
        guardRow->addWidget(m_driveGuard);
        auto* testGuard = new QPushButton(tr("Test −12 dB"), this);
        testGuard->setToolTip(tr("Apply a temporary −12 dB drive-guard trim for "
                                 "3 seconds so the GUARD badge and the output row "
                                 "can be checked without overdriving."));
        testGuard->setEnabled(m_driveGuard->isChecked());
        connect(m_driveGuard, &QCheckBox::toggled, testGuard, &QWidget::setEnabled);
        connect(testGuard, &QPushButton::clicked, this, [this]() {
            if (!m_model) { return; }
            TxChannel* tx = m_model->txChannel();
            if (!tx) { return; }
            QPointer<TxChannel> guard(tx);
            const double previous = tx->autoDriveTrimDb();
            tx->setAutoDriveTrimDb(-12.0);
            QTimer::singleShot(3000, this, [guard, previous]() {
                if (guard) { guard->setAutoDriveTrimDb(previous); }
            });
        });
        guardRow->addWidget(testGuard);
        auto* resetGuard = new QPushButton(tr("Reset"), this);
        resetGuard->setToolTip(tr("Release the drive-guard input trim immediately."));
        connect(resetGuard, &QPushButton::clicked, this, [this]() {
            if (!m_model) { return; }
            if (TxChannel* tx = m_model->txChannel()) {
                tx->setAutoDriveTrimDb(0.0);
            }
        });
        guardRow->addWidget(resetGuard);
        guardRow->addStretch(1);
        outer->addLayout(guardRow);

        auto* speedRow = new QHBoxLayout;
        m_txGuardAttack = addGuardAttackCombo(
            speedRow, this, QStringLiteral("tx/guardAttack"), m_driveGuard);
        m_txGuardRelease = addGuardReleaseCombo(
            speedRow, this, QStringLiteral("tx/guardRelease"), m_driveGuard);
        speedRow->addStretch(1);
        outer->addLayout(speedRow);
    }

    if (path == Path::Rx) {
        auto* placement = new QGroupBox(tr("Placement"), this);
        auto* grid = new QGridLayout(placement);
        grid->setContentsMargins(8, 6, 8, 6);
        grid->setHorizontalSpacing(8);
        grid->setVerticalSpacing(4);
        grid->setColumnStretch(1, 1);

        grid->addWidget(new QLabel(tr("RX EQ"), placement), 0, 0);
        m_rxEqPlacement = new QComboBox(placement);
        m_rxEqPlacement->setAccessibleName(tr("RX EQ placement"));
        m_rxEqPlacement->addItem(tr("Post-AGC (default)"), 1);
        m_rxEqPlacement->addItem(tr("Pre-AGC"), 0);
        m_rxEqPlacement->setToolTip(tr("Pre-AGC puts the curve in the AGC's path. "
                                       "Post-AGC keeps the curve, the NR estimate "
                                       "and the AGC independent."));
        grid->addWidget(m_rxEqPlacement, 0, 1);
        m_rxEqPlacementNote = new QLabel(tr("applies at next key"), placement);
        m_rxEqPlacementNote->setStyleSheet(QStringLiteral("color: #8fa8c0; font-size: 10px;"));
        grid->addWidget(m_rxEqPlacementNote, 0, 2);
        connect(m_rxEqPlacement, QOverload<int>::of(&QComboBox::activated), this,
                [this](int index) {
            if (!m_model) { return; }
            m_model->rxEqModel().setRxEqPosition(
                m_rxEqPlacement->itemData(index).toInt());
        });

        grid->addWidget(new QLabel(tr("Noise reduction"), placement), 1, 0);
        m_nrPlacement = new QComboBox(placement);
        m_nrPlacement->setAccessibleName(tr("Noise reduction placement"));
        m_nrPlacement->addItem(tr("Post-AGC (default)"), 1);
        m_nrPlacement->addItem(tr("Pre-AGC"), 0);
        m_nrPlacement->setToolTip(tr("Live. Sets the position of the active NR "
                                     "stage (NR1, NR2 or NR3); the other NR "
                                     "stages keep their own setting."));
        grid->addWidget(m_nrPlacement, 1, 1);
        auto* nrNote = new QLabel(tr("live"), placement);
        nrNote->setStyleSheet(QStringLiteral("color: #8fa8c0; font-size: 10px;"));
        grid->addWidget(nrNote, 1, 2);
        connect(m_nrPlacement, QOverload<int>::of(&QComboBox::activated), this,
                [this](int index) {
            if (!m_model) { return; }
            SliceModel* slice = m_model->activeSlice();
            if (!slice) { return; }
            const NrPosition position = m_nrPlacement->itemData(index).toInt() == 0
                ? NrPosition::PreAgc
                : NrPosition::PostAgc;
            switch (slice->activeNr()) {
            case NrSlot::NR1: slice->setNr1Position(position); break;
            case NrSlot::NR2: slice->setNr2Position(position); break;
            case NrSlot::NR3: slice->setNr3Position(position); break;
            default: break;
            }
        });

        auto* resetPlacement = new QPushButton(tr("Reset"), placement);
        resetPlacement->setToolTip(tr("Set RX EQ and the active NR stage back to "
                                       "Post-AGC."));
        grid->addWidget(resetPlacement, 2, 0, 1, 3);
        connect(resetPlacement, &QPushButton::clicked, this, [this]() {
            if (!m_model) { return; }
            m_model->rxEqModel().setRxEqPosition(1);
            SliceModel* slice = m_model->activeSlice();
            if (!slice) { return; }
            switch (slice->activeNr()) {
            case NrSlot::NR1: slice->setNr1Position(NrPosition::PostAgc); break;
            case NrSlot::NR2: slice->setNr2Position(NrPosition::PostAgc); break;
            case NrSlot::NR3: slice->setNr3Position(NrPosition::PostAgc); break;
            default: break;
            }
        });

        outer->addWidget(placement);

        auto* guardRow = new QHBoxLayout;
        m_rxGuard = new QCheckBox(tr("RX audio guard (trim EQ on overdrive)"), this);
        m_rxGuard->setChecked(
            AppSettings::instance().value(QStringLiteral("rx/audioGuard"),
                                          QStringLiteral("True")).toString()
            != QStringLiteral("False"));
        m_rxGuard->setToolTip(tr("Ratchet the graphic-EQ preamp down when the "
                                 "post-EQ audio reaches full scale. The saved "
                                 "curve and the AF/master settings are untouched."));
        connect(m_rxGuard, &QCheckBox::toggled, this, [](bool on) {
            AppSettings& s = AppSettings::instance();
            s.setValue(QStringLiteral("rx/audioGuard"),
                       on ? QStringLiteral("True") : QStringLiteral("False"));
            s.save();
        });
        guardRow->addWidget(m_rxGuard);
        auto* testRxGuard = new QPushButton(tr("Test −6 dB"), this);
        testRxGuard->setToolTip(tr("Apply a temporary −6 dB RX guard trim for "
                                   "3 seconds so the GUARD value can be checked."));
        testRxGuard->setEnabled(m_rxGuard->isChecked());
        connect(m_rxGuard, &QCheckBox::toggled, testRxGuard, &QWidget::setEnabled);
        connect(testRxGuard, &QPushButton::clicked, this, [this]() {
            if (!m_model) { return; }
            SliceModel* slice = m_model->activeSlice();
            if (!slice) { return; }
            RxChannel* rx = m_model->rxChannelForSlice(slice->sliceIndex());
            if (!rx) { return; }
            QPointer<RxChannel> guard(rx);
            const double previous = rx->eqPreampTrimDb();
            rx->setEqPreampTrimDb(-6.0);
            QTimer::singleShot(3000, this, [guard, previous]() {
                if (guard) { guard->setEqPreampTrimDb(previous); }
            });
        });
        auto* resetRxGuard = new QPushButton(tr("Reset"), this);
        resetRxGuard->setToolTip(tr("Release the RX guard EQ-preamp trim immediately."));
        connect(resetRxGuard, &QPushButton::clicked, this, [this]() {
            if (!m_model) { return; }
            SliceModel* slice = m_model->activeSlice();
            if (!slice) { return; }
            if (RxChannel* rx = m_model->rxChannelForSlice(slice->sliceIndex())) {
                rx->setEqPreampTrimDb(0.0);
            }
        });
        guardRow->addWidget(testRxGuard);
        guardRow->addWidget(resetRxGuard);
        guardRow->addStretch(1);
        outer->addLayout(guardRow);

        auto* speedRow = new QHBoxLayout;
        m_rxGuardAttack = addGuardAttackCombo(
            speedRow, this, QStringLiteral("rx/guardAttack"), m_rxGuard);
        m_rxGuardRelease = addGuardReleaseCombo(
            speedRow, this, QStringLiteral("rx/guardRelease"), m_rxGuard);
        speedRow->addStretch(1);
        outer->addLayout(speedRow);
    }

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* body = new QWidget(scroll);
    m_rowsLayout = new QVBoxLayout(body);
    m_rowsLayout->setContentsMargins(0, 0, 0, 0);
    m_rowsLayout->setSpacing(4);

    const QStringList txStages = {
        tr("Mic / panel gain"), tr("TX EQ"), tr("Leveler"), tr("CFC"),
        tr("PROC / COMP"), tr("TX bandpass"), tr("ALC"), tr("TX output"),
        tr("MON / monitor") };
    const QStringList rxStages = {
        tr("NB"), tr("NB2"), tr("SNB"), tr("ANF"), tr("Bandpass (pre-AGC)"),
        tr("AGC"), tr("Noise reduction"), tr("Bandpass (post-AGC)"), tr("RX EQ"),
        tr("APF"), tr("Dolly"), tr("AF (slice)"), tr("Master volume"),
        tr("Output (post-resampler)") };

    for (const QString& name : (path == Path::Tx ? txStages : rxStages)) {
        addRow(name, QString());
    }
    m_rowsLayout->addStretch(1);
    scroll->setWidget(body);
    outer->addWidget(scroll, 1);

    auto* closeRow = new QHBoxLayout;
    closeRow->addStretch(1);
    auto* close = new QPushButton(tr("Close"), this);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    closeRow->addWidget(close);
    outer->addLayout(closeRow);

    m_timer = new QTimer(this);
    m_timer->setInterval(100);
    connect(m_timer, &QTimer::timeout, this, &AudioChainDialog::refresh);
    m_timer->start();
    refresh();
}

AudioChainDialog::~AudioChainDialog() = default;

void AudioChainDialog::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
    if (m_model) {
        SliceModel* slice = m_model->activeSlice();
        if (RxChannel* rx = slice ? m_model->rxChannelForSlice(slice->sliceIndex())
                                  : nullptr) {
            rx->setRxProbesEnabled(true);
        }
    }
}

void AudioChainDialog::hideEvent(QHideEvent* event)
{
    if (m_model) {
        SliceModel* slice = m_model->activeSlice();
        if (RxChannel* rx = slice ? m_model->rxChannelForSlice(slice->sliceIndex())
                                  : nullptr) {
            rx->setRxProbesEnabled(false);
        }
    }
    QDialog::hideEvent(event);
}

void AudioChainDialog::addRow(const QString& name, const QString& detail)
{
    if (!m_rowsLayout) { return; }
    auto* host = m_rowsLayout->parentWidget();
    if (!host) { return; }

    auto* row = new QHBoxLayout;
    auto* nameLabel = new QLabel(name, host);
    nameLabel->setMinimumWidth(120);
    row->addWidget(nameLabel);
    auto* detailLabelWidget = detailLabel(host);
    detailLabelWidget->setText(detail);
    detailLabelWidget->setMinimumWidth(130);
    row->addWidget(detailLabelWidget, 1);
    auto* meter = new QProgressBar(host);
    meter->setRange(0, 100);
    meter->setValue(0);
    meter->setTextVisible(false);
    meter->setFixedHeight(10);
    meter->setMinimumWidth(110);
    row->addWidget(meter);
    auto* reading = readingLabel(host);
    row->addWidget(reading);
    m_rowsLayout->addLayout(row);

    Row r;
    r.detail = detailLabelWidget;
    r.meter = meter;
    r.reading = reading;
    m_rows.append(r);
}

int AudioChainDialog::meterPercent(double db)
{
    if (!std::isfinite(db)) { return 0; }
    return int(std::clamp((db + 80.0) / 80.0, 0.0, 1.0) * 100.0);
}

void AudioChainDialog::setRow(int index, bool present, double db,
                              const QString& detail)
{
    if (index < 0 || index >= m_rows.size()) { return; }
    Row& row = m_rows[index];
    if (row.detail) { row.detail->setText(detail); }
    if (!row.meter || !row.reading) { return; }
    if (!present || !std::isfinite(db) || db < -200.0) {
        row.meter->setValue(0);
        row.reading->setText(QStringLiteral("—"));
        return;
    }
    row.meter->setValue(meterPercent(db));
    row.reading->setText(QStringLiteral("%1 dB").arg(db, 0, 'f', 1));
}

void AudioChainDialog::refresh()
{
    if (!m_model) { return; }
    if (m_path == Path::Tx) {
        TxChannel* tx = m_model->txChannel();
        TransmitModel& tm = m_model->transmitModel();
        const double none = -400.0;
        const double mic = tx ? tx->txMeter(TxMeterType::MicPeak) : none;
        const double eq = tx ? tx->getEqMeter() : none;
        const double lvlr = tx ? tx->getLvlrMeter() : none;
        const double cfc = tx ? tx->getCfcMeter() : none;
        const double comp = tx ? tx->getCompMeter() : none;
        const double alc = tx ? tx->getAlcMeter() : none;
        const double out = tx ? tx->txMeter(TxMeterType::OutPeak) : none;

        setRow(0, tx != nullptr, mic,
               tr("Mic gain %1 dB").arg(tm.micGainDb()));
        setRow(1, tx != nullptr, eq, tm.txEqEnabled() ? tr("on") : tr("off"));
        setRow(2, tx != nullptr, lvlr, tm.txLevelerOn()
               ? tr("on, %1 dB").arg(tm.txLevelerMaxGain())
               : tr("off"));
        setRow(3, tx != nullptr, cfc, tm.cfcEnabled() ? tr("on") : tr("off"));
        setRow(4, tx != nullptr, comp, tm.cpdrOn()
               ? tr("on, level %1 dB").arg(tm.cpdrLevelDb())
               : tr("off"));
        setRow(5, false, none, tr("always in line"));
        setRow(6, tx != nullptr, alc, tr("always on"));
        QString outDetail = out >= -0.5 ? tr("post-ALC — CLIP") : tr("post-ALC");
        if (tx != nullptr && tx->autoDriveTrimDb() < -0.1) {
            outDetail += tr(" · GUARD %1 dB")
                             .arg(int(std::lround(tx->autoDriveTrimDb())));
        }
        setRow(7, tx != nullptr, out, outDetail);
        setRow(8, false, none, tr("MON is a TX tap"));
        if (m_driveGuard) {
            const double trim = tx != nullptr ? tx->autoDriveTrimDb() : 0.0;
            const QString guardText = trim < -0.5
                ? tr("Drive guard (trimming %1 dB)")
                      .arg(int(std::lround(trim)))
                : tr("Drive guard (trim input on overdrive)");
            if (m_driveGuard->text() != guardText) {
                m_driveGuard->setText(guardText);
            }
        }
        return;
    }

    SliceModel* slice = m_model->activeSlice();
    RxChannel* rx = slice ? m_model->rxChannelForSlice(slice->sliceIndex()) : nullptr;
    if (rx && !rx->rxProbesEnabled()) { rx->setRxProbesEnabled(true); }

    if (m_rxEqPlacement) {
        QSignalBlocker block(m_rxEqPlacement);
        const int index = m_rxEqPlacement->findData(m_model->rxEqModel().rxEqPosition());
        if (index >= 0 && index != m_rxEqPlacement->currentIndex()) {
            m_rxEqPlacement->setCurrentIndex(index);
        }
        if (m_rxEqPlacementNote) {
            m_rxEqPlacementNote->setText(rx && rx->eqPositionPending()
                ? tr("queued — applies at next key") : tr("applied"));
        }
    }
    NrPosition nrPosition = NrPosition::PostAgc;
    bool nrPositionKnown = false;
    if (m_nrPlacement) {
        QSignalBlocker block(m_nrPlacement);
        NrPosition position = NrPosition::PostAgc;
        bool supported = slice != nullptr;
        if (slice) {
            switch (slice->activeNr()) {
            case NrSlot::NR1: position = slice->nr1Position(); break;
            case NrSlot::NR2: position = slice->nr2Position(); break;
            case NrSlot::NR3: position = slice->nr3Position(); break;
            default: supported = false; break;
            }
        }
        m_nrPlacement->setEnabled(supported);
        if (supported) {
            nrPosition = position;
            nrPositionKnown = true;
            const int index = m_nrPlacement->findData(static_cast<int>(position));
            if (index >= 0 && index != m_nrPlacement->currentIndex()) {
                m_nrPlacement->setCurrentIndex(index);
            }
        }
    }

    const double rxGuard = rx ? rx->eqPreampTrimDb() : 0.0;
    if (m_rxGuard) {
        const QString guardText = rxGuard < -0.5
            ? tr("RX audio guard (trimming %1 dB)").arg(int(std::lround(rxGuard)))
            : tr("RX audio guard (trim EQ on overdrive)");
        if (m_rxGuard->text() != guardText) { m_rxGuard->setText(guardText); }
    }

    const auto probe = [rx](int index) {
        return rx ? rx->rxProbeDb(index) : -400.0;    };

    const auto nrName = [](NrSlot slot) {
        switch (slot) {
        case NrSlot::NR1:  return QStringLiteral("NR1");
        case NrSlot::NR2:  return QStringLiteral("NR2");
        case NrSlot::NR3:  return QStringLiteral("NR3");
        case NrSlot::NR4:  return QStringLiteral("NR4");
        case NrSlot::DFNR: return QStringLiteral("DFNR");
        case NrSlot::BNR:  return QStringLiteral("BNR");
        case NrSlot::MNR:  return QStringLiteral("MNR");
        case NrSlot::NNR:  return QStringLiteral("NNR");
        case NrSlot::Off:
        default:           return QStringLiteral("off");
        }
    };

    const bool snbOn = slice && slice->snbEnabled();
    const bool anfOn = slice && slice->anfEnabled();
    const bool nrOn = slice && slice->activeNr() != NrSlot::Off;
    const bool apfOn = rx && rx->apfEnabled();

    setRow(0, false, -400.0, tr("see DSP controls"));
    setRow(1, false, -400.0, tr("see DSP controls"));
    setRow(2, rx != nullptr && snbOn, probe(0),
           snbOn ? tr("on") : tr("off"));
    setRow(3, rx != nullptr && anfOn, probe(1),
           anfOn ? tr("on") : tr("off"));
    setRow(4, rx != nullptr, probe(1), tr("pre-AGC"));
    const double agcApplied = probe(3) - probe(1);
    setRow(5, rx != nullptr, probe(3),
           [&]() {
               QString detail = (probe(3) < -200.0 || probe(1) < -200.0)
                   ? tr("gain —")
                   : tr("gain %1%2 dB")
                         .arg(agcApplied >= 0.0 ? QStringLiteral("+")
                                                : QString())
                         .arg(agcApplied, 0, 'f', 1);
                if (slice && slice->autoAgcEnabled()) {
                    if (slice->stationAutoAgcNoiseFloorValid()) {
                        const int floor = int(std::lround(slice->stationAutoAgcNoiseFloorDbm()));
                        const int cal = int(std::lround(slice->autoAgcFloorCalDb()));
                        const int off = int(std::lround(slice->autoAgcOffset()));
                        detail += tr(" · NF %1 dB · cal %2%3 · offset %4%5")
                                      .arg(floor)
                                      .arg(cal >= 0 ? QStringLiteral("+") : QString())
                                      .arg(cal)
                                      .arg(off >= 0 ? QStringLiteral("+") : QString())
                                      .arg(off);
                    } else {
                        detail += tr(" · NF awaiting");
                    }
                }
               if (rx) {
                   detail += tr(" · top %1 dB")
                       .arg(rx->readBackAgcTop(), 0, 'f', 0);
               }
               return detail;
           }());
    setRow(6, rx != nullptr && nrOn, probe(4),
           nrOn ? nrName(slice->activeNr())
                      + (nrPositionKnown && nrPosition == NrPosition::PreAgc
                             ? tr(" (pre-AGC)")
                             : tr(" (post-AGC)"))
                : tr("off"));
    setRow(7, rx != nullptr, probe(5), tr("post-AGC"));
    setRow(8, rx != nullptr, probe(6),
           [&]() {
               QString detail = m_model->rxEqModel().rxEqEnabled()
                   ? (m_model->rxEqModel().rxEqPosition() == 0
                          ? tr("on, pre-AGC")
                          : tr("on, post-AGC"))
                   : tr("off");
               if (rxGuard < -0.1) {
                   detail += tr(" · GUARD %1 dB")
                                 .arg(int(std::lround(rxGuard)));
               }
               return detail;
           }());
    setRow(9, rx != nullptr && apfOn, probe(7),
           apfOn ? tr("on") : tr("off"));
    setRow(10, false, -400.0, tr("not exposed yet"));
    setRow(11, false, -400.0, tr("slice AF"));
    setRow(12, false, -400.0, tr("master"));
    setRow(13, rx != nullptr, probe(8), tr("post-resampler"));
}

} // namespace NereusSDR
