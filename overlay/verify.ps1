# Guard the WD5Y overlay against silent loss during upstream merges.
#
#   powershell -ExecutionPolicy Bypass -File overlay\verify.ps1
#
# Exits non-zero when a protected WD5Y item is missing from the tree or from
# the exported overlay patches.
[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$failures = New-Object System.Collections.Generic.List[string]
$checks = 0

function Check-Contains([string]$path, [string]$needle, [string]$what) {
    $script:checks++
    $full = Join-Path $root $path
    if (-not (Test-Path $full)) {
        $script:failures.Add("$what`: missing file $path")
        return
    }
    if (-not (Select-String -Path $full -SimpleMatch -Pattern $needle -Quiet)) {
        $script:failures.Add("$what`: '$needle' not found in $path")
    }
}

function Check-Exists([string]$path, [string]$what) {
    $script:checks++
    if (-not (Test-Path (Join-Path $root $path))) {
        $script:failures.Add("$what`: missing $path")
    }
}

# --- PA Gain settings (groups 0011 / 0009 / 0006 / 0015) -------------------
Check-Contains "src/gui/setup/PaSetupPages.cpp" "Auto-Calibrate Sequence" "PA Gain Auto-Calibrate"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "m_autoCalPanel" "PA Gain Auto-Calibrate panel"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "m_autoCalTuneButton" "PA Gain TUNE keying"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "m_autoCalTargetWatts" "PA Gain target watts"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "onAutoCalWatchdog" "PA Gain watchdog"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "openLinearizationPopup" "PA Band Linearization popup"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "refreshAdjustTargets" "per-band watt targets"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "m_linearPointButtons" "wattage point buttons"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "selectLinearPoint" "wattage point selection"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "applyAutoCalGain" "Auto-Calibrate gain apply"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "PaAutoCal/PowerSource" "Auto-Calibrate power source"
Check-Contains "src/gui/setup/PaSetupPages.cpp" "setTunePowerForBand" "RF/Tune Power drive during calibration"
Check-Contains "src/core/CalibrationController.cpp" "m_loaded" "CalibrationController loaded guard"
Check-Contains "src/gui/applets/TxPowerSection.cpp" "LimitSlider" "RF/Tune Power LimitSlider"
Check-Exists "src/gui/widgets/LimitSlider.cpp" "LimitSlider widget"

# --- WaveNode / HF-Auto -----------------------------------------------------
Check-Exists "src/gui/applets/WaveNodeApplet.cpp" "WaveNode native applet"
Check-Exists "src/gui/applets/HfAutoApplet.cpp" "HF-Auto native applet"
Check-Exists "src/gui/HelperApps.cpp" "helper supervision"
Check-Exists "src/gui/HfAutoMmio.cpp" "HF-Auto MMIO client"
Check-Exists "src/gui/containers/HfAutoControls.cpp" "HF-Auto controls"
Check-Contains "src/gui/instruments/HelperContent.cpp" "helper.wavenode_spectrum" "WaveNode Output Spectrum"
Check-Contains "src/gui/MainWindow.cpp" "sendHfAutoStartupFrequency" "HF-Auto startup frequency"
Check-Contains "src/gui/MainWindow.cpp" "Helpers/HfAutoFollow" "HF-Auto follow switch"

# --- WaveNode SWR Protect test (WD5Y overlay) -------------------------------
Check-Exists "src/gui/applets/WaveNodeSwrTest.h" "WaveNode SWR test interface"
Check-Contains "src/gui/applets/WaveNodeSwrTest.h" "WaveNodeSwrTest" "WaveNode SWR test namespace"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "setLocalOverride" "WaveNode SWR test local override"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "SWR TRIPPED" "WaveNode SWR test fault text"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "outboundQueued" "SWRRESET clears the test"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "Reset SWR Test" "WaveNode right-click SWR reset"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "containerWaveNodeSwrTest" "Container Settings SWR test button"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "containerWaveNodeSwrTestStatus" "Container Settings SWR test status"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "refreshWaveNodeSwrTest" "Container Settings SWR test refresh"
Check-Contains "src/gui/containers/ContainerWidget.cpp" "WaveNodeSwrTest::start" "Container menu SWR test action"
Check-Contains "src/core/mmio/MmioEndpoint.cpp" "setLocalOverride" "MMIO local override support"
Check-Contains "src/core/mmio/ExternalVariableEngine.cpp" "outboundQueued" "MMIO outbound command notice"

# --- Anvelina Exciter TX protect (WD5Y overlay) ------------------------------
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "containerWaveNodeExciterTxProtect" "Container Settings Anvelina protect checkbox"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "containerWaveNodeExciterTuneBypass" "Container Settings Anvelina TUNE bypass checkbox"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "Helpers/WaveNodeAnvelinaTxProtect" "Anvelina protect setting key"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "Helpers/WaveNodeAnvelinaTuneBypass" "Anvelina TUNE bypass setting key"
Check-Contains "src/models/RadioModel.cpp" "updateWaveNodeExciterProtect" "RadioModel Anvelina protect interlock"
Check-Contains "src/models/RadioModel.cpp" "waveNodeSwrProtectEngaged" "RadioModel Zjjg SWR trip reader"
Check-Contains "src/models/RadioModel.cpp" "m_waveNodeTuneEntry" "RadioModel TUNE bypass entry"
Check-Contains "src/models/RadioModel.cpp" "setWaveNodeExciterBlocked" "RadioModel exciter block apply"
Check-Contains "src/core/MoxController.cpp" "setWaveNodeExciterBlocked" "MoxController exciter gate"
Check-Contains "src/core/MoxController.h" "m_waveNodeExciterBlocked" "MoxController exciter block field"

# --- WaveNode per-item fit / Arrange (WD5Y overlay) --------------------------
Check-Contains "src/gui/meters/TextOverlayItem.h" "setFitTextToItem" "TextOverlay per-item fit setter"
Check-Contains "src/gui/meters/TextOverlayItem.h" "m_fitTextToItem" "TextOverlay per-item fit field"
Check-Contains "src/gui/meters/TextOverlayItem.cpp" "fitSwapFont" "TextOverlay fit-to-item font"
Check-Contains "src/gui/meters/TextOverlayItem.cpp" "m_fitTextToItem" "TextOverlay fit-to-item paint branch"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "setFitTextToItem(true)" "WaveNode face per-item fit"

# --- Container width anchor (WD5Y overlay) -----------------------------------
Check-Contains "src/gui/containers/ContainerWidget.h" "setAnchorWidthPx" "container width anchor setter"
Check-Contains "src/gui/containers/ContainerWidget.h" "m_anchorWidthPx" "container width anchor field"
Check-Contains "src/gui/containers/ContainerWidget.cpp" "Anchor width (fixed)" "container menu width anchor"
Check-Contains "src/gui/containers/ContainerWidget.cpp" "applyWidthSizing" "container width anchor sizing"
Check-Contains "src/gui/containers/ContainerManager.cpp" "anchorWidthPx" "container width anchor persistence"
Check-Contains "src/gui/containers/ContainerManager.cpp" "widthAnchorRequested" "container width anchor wiring"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "containerAnchorWidth" "Container Settings width anchor"
Check-Contains "src/gui/containers/ContainerWidget.cpp" "setWidthAnchorAlongGroup" "horizontal group width anchor"
Check-Contains "src/gui/containers/ContainerWidget.cpp" "Anchor widths of all pallets" "group anchor-all menu action"
Check-Contains "src/gui/containers/ContainerManager.cpp" "setGroupWidthAnchored" "group anchor-all apply"
Check-Contains "src/gui/containers/GroupContainerHost.cpp" "isAnchoredChild" "group splitter honours anchored children"

# --- WaveNode add / delete items (WD5Y overlay) ------------------------------
Check-Exists "src/gui/applets/WaveNodeItemsDialog.h" "WaveNode items dialog header"
Check-Exists "src/gui/applets/WaveNodeItemsDialog.cpp" "WaveNode items dialog source"
Check-Contains "src/gui/applets/WaveNodeItemsDialog.cpp" "waveNodeItemsCatalog" "WaveNode item catalog list"
Check-Contains "src/gui/applets/WaveNodeItemsDialog.cpp" "waveNodeItemsMmio" "WaveNode MMIO value list"
Check-Contains "src/gui/applets/WaveNodeItemsDialog.cpp" "WAVENODEREADOUT" "WaveNode reading item creation"
Check-Contains "src/gui/applets/WaveNodeItemsDialog.cpp" "WAVENODEROUND" "WaveNode round meter item creation"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "addFaceEntry" "WaveNode add face item"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "removeFaceEntry" "WaveNode delete face item"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "Add, edit or delete items" "WaveNode items menu action"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "WAVENODEFACE" "WaveNode face option entry"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "readoutsDismissed" "WaveNode deleted readout stays deleted"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "Delete selected item" "WaveNode delete selected item"
Check-Contains "src/gui/containers/ContainerWidget.cpp" "waveNodeItemsRequested" "container menu items action"
Check-Contains "src/gui/containers/ContainerManager.cpp" "showItemsDialog" "container menu opens items window"
Check-Contains "CMakeLists.txt" "WaveNodeItemsDialog.cpp" "WaveNode items dialog in build"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "waveNodeTempPlaced" "placed temperature item marker"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "temperatureItemPlaced" "placed temperature item keeps its rectangle"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "temperatureCelsiusTwin" "temperature C/F twin mapping"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "temperatureTwinName" "temperature twin follows placed item"

# --- VFO / CPU / GPU --------------------------------------------------------
Check-Contains "src/gui/widgets/VfoWidget.cpp" "FrequencyDigitsLabel" "VFO per-digit toggle"
Check-Contains "src/gui/widgets/VfoWidget.cpp" "followWheelDigit" "VFO wheel-digit follow"
Check-Contains "src/gui/widgets/VfoWidget.cpp" "muteChanged" "VFO mute/audio icon"
Check-Contains "src/gui/MainWindow.cpp" "readGpuPercent" "GPU usage readout"
Check-Contains "src/gui/widgets/SystemTile.cpp" "setGpuPercent" "GPU tile row"
Check-Contains "src/gui/widgets/SystemTile.cpp" "No GPU detected" "GPU badge NA without GPU"
Check-Exists "src/core/platform/ProcessPriority.cpp" "High CPU/GPU priority option"
Check-Contains "src/core/platform/ProcessPriority.cpp" "HIGH_PRIORITY_CLASS" "Windows High CPU priority"
Check-Contains "src/gui/setup/GeneralOptionsPage.cpp" "chkGeneralHighPriority" "High priority checkbox"
Check-Contains "src/gui/MainWindow.cpp" "nnrModelMenuEntries" "Four NNR menu model entries"
Check-Exists "src/gui/SystemUsageDialog.cpp" "process CPU/GPU usage window"
Check-Exists "src/core/platform/HybridCpu.cpp" "Intel P-core support"

# --- WD5Y overlay addition: PureSignal 3.0 fine-tuning (WDSP 2.2.0) ---------
# Explicitly a WD5Y overlay integration: the stock WDSP 2.2.0 engine and its
# original authors stay credited; these are optional WD5Y-added controls.
Check-Contains "third_party/wdsp/src/calcc.c" "SetPSEMAAlpha" "WD5Y PS EMA alpha setter"
Check-Contains "third_party/wdsp/src/calcc.c" "SetPSStabilize" "WD5Y PS stabilize setter"
Check-Contains "third_party/wdsp/src/calcc.c" "SetPSPinMode" "WD5Y PS pin mode setter"
Check-Contains "third_party/wdsp/src/calcc.c" "SetPSIntsAndSpi" "WD5Y PS TINT mapping setter"
Check-Contains "third_party/wdsp/src/calcc.c" "SetPSOutlierSigma" "WD5Y PS outlier sigma setter"
Check-Contains "third_party/wdsp/src/calcc.c" "SetPSEQEnable" "WD5Y PS EQ density setter"
Check-Contains "third_party/wdsp/src/calcc.c" "SetPSDCBEnable" "WD5Y PS DCB enable setter"
Check-Contains "third_party/wdsp/src/calcc.c" "ResetPSAdvancedParams" "WD5Y PS reset tuning setter"
Check-Contains "third_party/wdsp/src/calcc.c" "Warren Pratt" "WDSP original author credit retained"
Check-Contains "third_party/wdsp/src/calcc.c" "WD5Y overlay: optional PureSignal 3.0 fine-tuning" "WD5Y PS tuning provenance comment"
Check-Contains "src/core/PureSignal.cpp" "feedbackTargetLevel" "PS feedback target offset helper"
Check-Contains "src/core/PureSignal.cpp" "feedbackThresholdScale" "PS indicator zone scaling"
Check-Contains "src/core/BoardCapabilities.cpp" "pureSignalFeedbackTargetOffsetForModel" "Anvelina Pro 3 feedback target default"
Check-Contains "src/core/BoardCapabilities.cpp" "ANVELINAPRO3" "Anvelina Pro 3 model default"
Check-Contains "src/models/PureSignalSettings.h" "feedbackTargetOffsetDb" "PS feedback target offset setting"
Check-Contains "src/gui/PsForm.cpp" "chkPSStbl" "PureSignal window STBL control"
Check-Contains "src/gui/PsForm.cpp" "comboPSTint" "PureSignal window TINT control"
Check-Contains "src/gui/PsForm.cpp" "udPSFBTargetOffset" "PureSignal window feedback target offset control"
Check-Contains "src/gui/PsForm.cpp" "Warren Pratt" "WDSP credit in PureSignal window provenance"
Check-Contains "src/gui/PsForm.cpp" "Yurij" "Anvelina Pro 3 credit in PureSignal window provenance"
Check-Contains "overlay/README.md" "WD5Y overlay addition: PureSignal 3.0 fine-tuning" "overlay README PS fine-tuning attribution"
Check-Contains "overlay/README.md" "Warren Pratt, NR0V" "overlay README WDSP credit"
Check-Contains "CHANGELOG.md" "WD5Y overlay integration" "CHANGELOG PS fine-tuning attribution"
Check-Contains "RELEASE-2026.12.21-wd5y.md" "PureSignal 3.0 fine-tuning (2026-12-24)" "release note PS fine-tuning attribution"
Check-Contains "RELEASE-2026.12.24-wd5y.md" "PureSignal 3.0 fine-tuning" "2026.12.24 release note PS fine-tuning attribution"
Check-Contains "RELEASE-2026.12.24-wd5y.md" "manual/auto Auto-tune IMD3" "2026.12.24 release note auto-tune feature"
Check-Contains "tests/tst_puresignal_hardware_peak.cpp" "tuningSettersReachNativeEngineAndResetToStock" "native PS tuning setter test"

# --- WD5Y overlay addition: manual/auto Auto-tune IMD3 (bench two-tone) -----
Check-Contains "src/models/PureSignalSettings.h" "imd3AutoTuneEnabled" "PS auto-tune persisted setting"
Check-Contains "src/models/PureSignalSettings.cpp" "Imd3AutoTuneEnabled" "PS auto-tune persistence key"
Check-Contains "src/core/session/MirrorPolicy.cpp" "imd3AutoTuneEnabled" "PS auto-tune mirror policy"
Check-Contains "src/core/PureSignal.h" "reportImd3Measurement" "PS auto-tune measurement entry"
Check-Contains "src/core/PureSignal.cpp" "IMD3 auto-tune: calibrating" "PS auto-tune bounded sweep state"
Check-Contains "src/core/PureSignal.cpp" "baseline tuning restored" "PS auto-tune baseline restore"
Check-Contains "src/core/PureSignal.cpp" "setImd3AutoTuneLocalGate" "PS auto-tune local-only gate"
Check-Contains "src/gui/MainWindow.cpp" "reportImd3Measurement" "PS auto-tune measurement forwarding"
Check-Contains "src/gui/PsForm.cpp" "chkPSImd3AutoTune" "PS auto-tune window control"
Check-Contains "src/gui/PsForm.cpp" "lblPSImd3AutoTuneStatus" "PS auto-tune status label"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "imd3AutoTune_sweepsCandidatesAppliesBestAndKeepsAutoCalPreference" "PS auto-tune sweep test"
Check-Contains "tests/tst_psform.cpp" "imd3AutoTuneControlRoundTripsManualAutoAndCancelsSweep" "PS auto-tune form control test"
Check-Contains "tests/tst_ps3_settings_persistence.cpp" "imd3AutoTuneEnabled" "PS auto-tune persistence test"

# --- EQ / CFC / guards / Power Hold ----------------------------------------
Check-Contains "src/gui/applets/RxEqDialog.cpp" "setSpectrumSamples" "RX EQ live waveform"
Check-Contains "src/gui/applets/TxEqDialog.cpp" "setSpectrumSamples" "TX EQ live waveform"
Check-Contains "src/gui/applets/RxEqDialog.cpp" "Audio/RxEq/ShowAudio" "RX EQ waveform toggle persistence"
Check-Contains "src/gui/applets/TxEqDialog.cpp" "Audio/TxEq/ShowAudio" "TX EQ waveform toggle persistence"
Check-Contains "src/gui/applets/TxCfcDialog.cpp" "cfc/showAudio" "CFC waveform toggle persistence"
Check-Contains "src/core/RxChannel.cpp" "RXAGetaSipF" "RX waveform tap is the post-EQ siphon"
Check-Contains "src/core/TxChannel.cpp" "TXAGetaSipF" "TX waveform tap is the post-CFC siphon"
Check-Contains "src/gui/applets/TxEqDialog.cpp" "FollowSnapshot" "EQ follow snapshot"
Check-Contains "src/gui/applets/TxCfcDialog.cpp" "TxWaveformStrip" "CFC waveform strip"
Check-Contains "src/gui/applets/RxApplet.cpp" "pollRxEqMeters" "RX EQ guards/badges"
Check-Contains "src/gui/applets/RxApplet.cpp" "m_rxEqBadgeRow->isHidden()" "RX guards poll while applet hidden by a tab"
Check-Contains "src/core/TxChannel.cpp" "stageGuardTrimDb" "TX stage guard"
Check-Contains "src/core/TxChannel.cpp" "pollStageGuards" "TX stage guard poll"
Check-Contains "src/gui/applets/TxApplet.cpp" "pollStageGuards" "TX stage guard poll call"
Check-Contains "src/gui/applets/AudioChainDialog.cpp" "refreshStageGuardGroup" "Audio Chain stage guard rows"
Check-Contains "src/models/RadioModel.cpp" "setRxPanelGuardTrimDb" "RX panel guard trim apply"
Check-Exists "src/core/StageGuard.cpp" "StageGuard core"
Check-Exists "src/core/PowerServo.cpp" "Power Hold servo"

# --- Text and text box items (2026-12-19) ----------------------------------
Check-Contains "src/gui/applets/WaveNodeItemsDialog.cpp" "Text box" "WaveNode Text box catalog item"
Check-Contains "src/gui/applets/WaveNodeItemsDialog.cpp" "waveNodeItemsEdit" "WaveNode edit selected text/box button"
Check-Contains "src/gui/applets/WaveNodeItemsDialog.cpp" "setTextOverlayBox" "WaveNode text/box style helper"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "editFaceEntryText" "WaveNode text/box editor entry point"
Check-Contains "src/gui/applets/WaveNodeApplet.cpp" "waveNodeTextBoxCheck" "WaveNode background box toggle"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "Text box" "Container Add Text box menu"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "styleOverlay" "Container Text/Text box preset"
Check-Contains "src/gui/containers/ContainerContentHost.cpp" "Edit text / box" "Container quick text/box edit action"

# --- PA voltage/current display smoothing (2026-12-18; per-window 2026-12-21) -
Check-Exists "src/gui/widgets/PaReadingSmoother.h" "PA reading smoother header (GUI display copy)"
Check-Exists "src/gui/widgets/PaRowDisplay.h" "PA tile display smoother/pacer header"
Check-Contains "src/gui/MainWindow.cpp" "PaRowDisplay" "PA tile per-window display smoother/pacer"
Check-Contains "src/gui/MainWindow.cpp" "restartPaRow" "PA tile reset on source/connection/calibration"
Check-Contains "src/models/RadioModel.cpp" "The status-bar PA tile smooths its own display copy" "PA model telemetry stays raw"
Check-Contains "src/gui/widgets/PaRowDisplay.h" "kPaintInterval{100}" "PA tile 10 Hz refresh pacing"
Check-Exists "tests/tst_pa_reading_smoother.cpp" "PA reading smoothing tests"

# --- Anvelina Pro 3 DX open collector outputs (DX OUT 7..10) ----------------
Check-Exists "src/core/AnvelinaDxOutputs.cpp" "Anvelina DX outputs model"
Check-Exists "src/core/AnvelinaDxOutputs.h" "Anvelina DX outputs header"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "Anvelina DX Outputs" "Anvelina DX Outputs group"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "DX OUT %1" "DX OUT 7..10 checkboxes"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "HPSDRModel::ANVELINAPRO3" "Anvelina DX group only on Anvelina Pro 3"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "m_dxAllOn" "Anvelina DX All on"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "m_dxAllOff" "Anvelina DX All off"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "m_dxReason" "Anvelina DX stopped note"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "Yury (EU2AV)" "Anvelina DX credit Yury"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "Aivars" "Anvelina DX credit Aivars"
Check-Contains "src/core/AnvelinaDxOutputs.cpp" "hardware/%1/oc/dx/out%2/%3" "Anvelina DX persistence keys"
Check-Contains "src/core/AnvelinaDxOutputs.cpp" "wireByte" "Anvelina DX wire byte"
Check-Contains "src/core/codec/CodecContext.h" "kDxWireMask = 0x1E" "Anvelina DX wire mask bits 1..4"
Check-Contains "src/core/codec/P2CodecOrionMkII.cpp" "buf[1397]" "Anvelina DX P2 byte 1397"
Check-Contains "src/core/codec/P1CodecAnvelinaPro3.cpp" "bank == 17" "Anvelina DX P1 bank 17"
Check-Contains "src/gui/setup/HardwarePage.cpp" "setDxOutputsAvailable" "Anvelina DX remote availability gate"
Check-Contains "src/core/OcMatrix.h" "dxMaskFor" "Anvelina DX extended P8..P11 matrix mask"
Check-Contains "src/core/OcMatrix.cpp" "dxMaskFor" "Anvelina DX extended P8..P11 matrix mask implementation"
Check-Contains "src/core/AnvelinaDxOutputs.h" "ExtendedPins" "Anvelina DX / extended P8..P11 mode"
Check-Contains "src/core/AnvelinaDxOutputs.cpp" "oc/dx/mode" "Anvelina DX mode persistence"
Check-Contains "src/core/RadioConnection.h" "setOcExtrasExtended" "Anvelina DX mode reaches the connection"
Check-Contains "src/core/P2RadioConnection.cpp" "composedOcExtrasByte" "Anvelina DX composed byte on P2"
Check-Contains "src/core/P1RadioConnection.cpp" "dxMaskFor" "Anvelina DX extended pins on P1"
Check-Contains "src/models/RadioModel.h" "bandOutputsExtras" "Anvelina DX live composed byte report"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "ocAnvelinaDxModeExtended" "Anvelina DX mode button"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "Extended OC pins" "Anvelina extended P8..P11 mode label"
Check-Contains "src/gui/setup/hardware/OcOutputsTab.cpp" "setAnvelinaDxPinsVisible" "Anvelina mode rearranges the OC tabs"
Check-Contains "src/gui/setup/hardware/OcOutputsHfTab.cpp" "setAnvelinaDxPinsVisible" "HF P8..P11 visibility"
Check-Contains "src/gui/setup/hardware/OcOutputsSwlTab.cpp" "setAnvelinaDxPinsVisible" "SWL P8..P11 visibility"
Check-Contains "src/gui/setup/hardware/OcOutputsHfTab.cpp" "setCurrentOcExtras" "Live OC state includes P8..P11"
Check-Contains "src/core/P2RadioConnection.cpp" "publishBandOutputExtras" "P2 reports composed DX byte for live LEDs"

# --- Containers / chrome / startup / scripts --------------------------------
Check-Contains "src/gui/containers/EdgeDockStrip.cpp" "setStripResizeLocked" "strip divider lock"
Check-Contains "src/gui/containers/ContainerManager.cpp" "setAllItemLocks" "universal item locks"
Check-Contains "src/gui/containers/ContainerManager.cpp" "setStripResizeLocked" "strip resize lock"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "containerSetMin" "container minimum set"
Check-Contains "src/gui/MainWindow.cpp" "Lock containers + items" "lock menu"
Check-Contains "src/gui/MainWindow.cpp" "m_actHelperWaveNode" "Helpers menu"
Check-Contains "src/gui/setup/StationHelperOptions.cpp" "Run at NereusSDR start" "start/exit script options"
Check-Contains "src/gui/ScriptRunner.cpp" "runStartScript" "ScriptRunner start script"
Check-Contains "src/models/RadioModel.cpp" "m_txAudioCheckMuteSaved" "TX/N RX mute model"
Check-Contains "src/gui/MainWindow.cpp" "scheduleAutoConnectRetry" "auto-connect retry"
Check-Contains "src/models/RadioModel.cpp" "withDiscoveredWireFacts" "Anvelina wire facts"

# --- 2027.01.01 release version and packaging ------------------------------
Check-Contains "CMakeLists.txt" "VERSION 2027.01.02" "CMake project version 2027.01.02"
Check-Contains "CMakeLists.txt" "2027.01.02-wd5y" "Display version 2027.01.02-wd5y"
Check-Contains "packaging/windows/build-msi.ps1" '"2027.01.02"' "MSI release version 2027.01.02"
Check-Contains "packaging/windows/build-msi.ps1" '"2.1.2.0"' "MSI product version 2.1.2.0"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.02-wd5y.md" "MSI docs stage 2027.01.02-wd5y release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r10.md" "MSI docs stage 2027.01.01-wd5y-r10 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r9.md" "MSI docs stage 2027.01.01-wd5y-r9 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r8.md" "MSI docs stage 2027.01.01-wd5y-r8 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r7.md" "MSI docs stage 2027.01.01-wd5y-r7 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r6.md" "MSI docs stage 2027.01.01-wd5y-r6 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r5.md" "MSI docs stage 2027.01.01-wd5y-r5 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r4.md" "MSI docs stage 2027.01.01-wd5y-r4 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r3.md" "MSI docs stage 2027.01.01-wd5y-r3 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r2.md" "MSI docs stage 2027.01.01-wd5y-r2 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y-r1.md" "MSI docs stage 2027.01.01-wd5y-r1 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2027.01.01-wd5y.md" "MSI docs stage 2027.01.01-wd5y release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r11.md" "MSI docs stage 2026.12.29-wd5y-r11 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r10.md" "MSI docs stage 2026.12.29-wd5y-r10 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r9.md" "MSI docs stage 2026.12.29-wd5y-r9 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r8.md" "MSI docs stage 2026.12.29-wd5y-r8 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r7.md" "MSI docs stage 2026.12.29-wd5y-r7 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r6.md" "MSI docs stage 2026.12.29-wd5y-r6 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r5.md" "MSI docs stage 2026.12.29-wd5y-r5 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r4.md" "MSI docs stage 2026.12.29-wd5y-r4 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r3.md" "MSI docs stage 2026.12.29-wd5y-r3 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y-r2.md" "MSI docs stage 2026.12.29-wd5y-r2 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.29-wd5y.md" "MSI docs stage 2026.12.29 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.27-wd5y.md" "MSI docs stage 2026.12.27 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.27-wd5y-r2.md" "MSI docs stage 2026.12.27-wd5y-r2 release note"
Check-Contains "packaging/windows/build-msi.ps1" "RELEASE-2026.12.27-wd5y-r3.md" "MSI docs stage 2026.12.27-wd5y-r3 release note"
Check-Contains "packaging/windows/build-portable.ps1" '"2027.01.02"' "Portable release version 2027.01.02"
Check-Contains "RELEASE-2026.12.27-wd5y.md" "Thetis v2.10.4 dev19" "2026.12.27 release note Thetis source version"
Check-Contains "RELEASE-2026.12.27-wd5y.md" "Richard Samphire" "2026.12.27 release note Thetis author credit"
Check-Contains "RELEASE-2026.12.27-wd5y.md" "Warren Pratt" "2026.12.27 release note WDSP credit"
Check-Contains "RELEASE-2026.12.27-wd5y.md" "J.J. Boyd" "2026.12.27 release note Nereus integration credit"
Check-Contains "RELEASE-2026.12.27-wd5y.md" "old WD5Y PA Gain page" "2026.12.27 release note keeps old WD5Y PA Gain page"
Check-Contains "RELEASE-2026.12.27-wd5y-r2.md" "1.12.27.2" "2026.12.27-wd5y-r2 release note MSI version"
Check-Contains "RELEASE-2026.12.27-wd5y-r2.md" "claude/rel-20261203-phone-6ba5c9" "2026.12.27-wd5y-r2 release note upstream branch review"
Check-Contains "RELEASE-2026.12.27-wd5y-r3.md" "1.12.27.3" "2026.12.27-wd5y-r3 release note MSI version"
Check-Contains "RELEASE-2026.12.27-wd5y-r3.md" "Thetis v2.10.4 dev20" "2026.12.27-wd5y-r3 release note Thetis dev20"
Check-Contains "RELEASE-2026.12.27-wd5y-r3.md" "claude/rel-20261203-logbook" "2026.12.27-wd5y-r3 release note upstream branch review"
Check-Contains "RELEASE-2026.12.27-wd5y-r3.md" "old WD5Y PA Gain page" "2026.12.27-wd5y-r3 release note keeps WD5Y overlay"
Check-Contains "RELEASE-2026.12.29-wd5y.md" "1.12.29.1" "2026.12.29-wd5y release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y.md" "Thetis v2.10.4 dev22" "2026.12.29-wd5y release note Thetis dev22"
Check-Contains "RELEASE-2026.12.29-wd5y.md" "claude/rel-20261203-logbook" "2026.12.29-wd5y release note upstream branch review"
Check-Contains "RELEASE-2026.12.29-wd5y.md" "old WD5Y PA Gain page" "2026.12.29-wd5y release note keeps WD5Y overlay"
Check-Contains "RELEASE-2026.12.29-wd5y-r2.md" "1.12.29.2" "2026.12.29-wd5y-r2 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r2.md" "RX Noise Floor" "2026.12.29-wd5y-r2 release note RX Noise Floor"
Check-Contains "RELEASE-2026.12.29-wd5y-r2.md" "look-ahead" "2026.12.29-wd5y-r2 release note look-ahead"
Check-Contains "RELEASE-2026.12.29-wd5y-r2.md" "schema remains" "2026.12.29-wd5y-r2 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r3.md" "1.12.29.3" "2026.12.29-wd5y-r3 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r3.md" "S-meter" "2026.12.29-wd5y-r3 release note S-meter alignment"
Check-Contains "RELEASE-2026.12.29-wd5y-r3.md" "schema remains" "2026.12.29-wd5y-r3 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r4.md" "1.12.29.4" "2026.12.29-wd5y-r4 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r4.md" "peak" "2026.12.29-wd5y-r4 release note peak-floor"
Check-Contains "RELEASE-2026.12.29-wd5y-r4.md" "schema remains" "2026.12.29-wd5y-r4 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r5.md" "1.12.29.5" "2026.12.29-wd5y-r5 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r5.md" "hybrid" "2026.12.29-wd5y-r5 release note Signal / Max Bin floor"
Check-Contains "RELEASE-2026.12.29-wd5y-r5.md" "schema remains" "2026.12.29-wd5y-r5 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r6.md" "1.12.29.6" "2026.12.29-wd5y-r6 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r6.md" "per-band" "2026.12.29-wd5y-r6 release note per-band floor"
Check-Contains "RELEASE-2026.12.29-wd5y-r6.md" "schema remains" "2026.12.29-wd5y-r6 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r7.md" "1.12.29.7" "2026.12.29-wd5y-r7 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r7.md" "persisted" "2026.12.29-wd5y-r7 release note persisted baselines"
Check-Contains "RELEASE-2026.12.29-wd5y-r7.md" "schema remains" "2026.12.29-wd5y-r7 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r8.md" "1.12.29.8" "2026.12.29-wd5y-r8 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r8.md" "Auto-Attenuate" "2026.12.29-wd5y-r8 release note Auto-Attenuate"
Check-Contains "RELEASE-2026.12.29-wd5y-r8.md" "Yurij (EU2AV)" "2026.12.29-wd5y-r8 release note preserves EU2AV credit"
Check-Contains "RELEASE-2026.12.29-wd5y-r8.md" "schema remains" "2026.12.29-wd5y-r8 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r9.md" "1.12.29.9" "2026.12.29-wd5y-r9 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r9.md" "Fit: PASS" "2026.12.29-wd5y-r9 release note Fit PASS flag"
Check-Contains "RELEASE-2026.12.29-wd5y-r9.md" "publish_display_failure" "2026.12.29-wd5y-r9 release note failed display copy"
Check-Contains "RELEASE-2026.12.29-wd5y-r9.md" "schema remains" "2026.12.29-wd5y-r9 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r9.md" "Recalibrate only when needed" "2026.12.29-wd5y-r9 release note demand mode"
Check-Contains "RELEASE-2026.12.29-wd5y-r10.md" "1.12.29.10" "2026.12.29-wd5y-r10 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r10.md" "Auto-ATT: ON" "2026.12.29-wd5y-r10 release note applet TX ATT readout"
Check-Contains "RELEASE-2026.12.29-wd5y-r10.md" "readback-only" "2026.12.29-wd5y-r10 release note safe TX ATT refresh"
Check-Contains "RELEASE-2026.12.29-wd5y-r10.md" "schema remains" "2026.12.29-wd5y-r10 release note schema"
Check-Contains "RELEASE-2026.12.29-wd5y-r11.md" "1.12.29.11" "2026.12.29-wd5y-r11 release note MSI version"
Check-Contains "RELEASE-2026.12.29-wd5y-r11.md" "demand mode" "2026.12.29-wd5y-r11 release note demand mode fix"
Check-Contains "RELEASE-2026.12.29-wd5y-r11.md" "schema remains" "2026.12.29-wd5y-r11 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y.md" "2.1.1.0" "2027.01.01-wd5y release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y.md" "ece3269" "2027.01.01-wd5y release note Thetis dev baseline"
Check-Contains "RELEASE-2027.01.01-wd5y.md" "a1437ef15" "2027.01.01-wd5y release note remote pan fix"
Check-Contains "RELEASE-2027.01.01-wd5y.md" "5b261f72f" "2027.01.01-wd5y release note spectrum level scale fix"
Check-Contains "RELEASE-2027.01.01-wd5y.md" "bae29519e" "2027.01.01-wd5y release note roundtable band fix"
Check-Contains "RELEASE-2027.01.01-wd5y.md" "schema remains" "2027.01.01-wd5y release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y.md" "transverter-support" "2027.01.01-wd5y release note deferred transverter branch"
Check-Contains "RELEASE-2027.01.01-wd5y.md" "digital-voice-modes" "2027.01.01-wd5y release note deferred digital voice branch"
Check-Contains "RELEASE-2027.01.01-wd5y-r1.md" "2.1.1.1" "2027.01.01-wd5y-r1 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r1.md" "Reverted" "2027.01.01-wd5y-r1 release note panadapter revert"
Check-Contains "RELEASE-2027.01.01-wd5y-r1.md" "schema remains" "2027.01.01-wd5y-r1 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r2.md" "2.1.1.2" "2027.01.01-wd5y-r2 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r2.md" "Zero floor at S0" "2027.01.01-wd5y-r2 release note S0 floor mode"
Check-Contains "RELEASE-2027.01.01-wd5y-r2.md" "schema remains" "2027.01.01-wd5y-r2 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r3.md" "2.1.1.3" "2027.01.01-wd5y-r3 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r3.md" "NFL now follows RX step ATT" "2027.01.01-wd5y-r3 release note ATT tracking"
Check-Contains "RELEASE-2027.01.01-wd5y-r3.md" "removed" "2027.01.01-wd5y-r3 release note forced mode removal"
Check-Contains "RELEASE-2027.01.01-wd5y-r3.md" "schema remains" "2027.01.01-wd5y-r3 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r4.md" "2.1.1.4" "2027.01.01-wd5y-r4 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r4.md" "Auto-Attenuate" "2027.01.01-wd5y-r4 release note Auto-Attenuate fix"
Check-Contains "RELEASE-2027.01.01-wd5y-r4.md" "LSTAYON" "2027.01.01-wd5y-r4 release note reset stall cause"
Check-Contains "RELEASE-2027.01.01-wd5y-r4.md" "schema remains" "2027.01.01-wd5y-r4 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r5.md" "2.1.1.5" "2027.01.01-wd5y-r5 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r5.md" "low-power refinement" "2027.01.01-wd5y-r5 release note low-power refinement"
Check-Contains "RELEASE-2027.01.01-wd5y-r5.md" "5 W" "2027.01.01-wd5y-r5 release note 5 W example"
Check-Contains "RELEASE-2027.01.01-wd5y-r5.md" "schema remains" "2027.01.01-wd5y-r5 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r6.md" "2.1.1.6" "2027.01.01-wd5y-r6 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r6.md" "Keep best IMD3 correction" "2027.01.01-wd5y-r6 release note best correction"
Check-Contains "RELEASE-2027.01.01-wd5y-r6.md" "WD5Y overlay item" "2027.01.01-wd5y-r6 release note WD5Y overlay item"
Check-Contains "RELEASE-2027.01.01-wd5y-r6.md" "session-scoped" "2027.01.01-wd5y-r6 release note session scope"
Check-Contains "RELEASE-2027.01.01-wd5y-r6.md" "schema remains" "2027.01.01-wd5y-r6 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r7.md" "2.1.1.7" "2027.01.01-wd5y-r7 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r7.md" "WD5Y overlay item" "2027.01.01-wd5y-r7 release note WD5Y overlay item"
Check-Contains "RELEASE-2027.01.01-wd5y-r7.md" "one-shot" "2027.01.01-wd5y-r7 release note one-shot"
Check-Contains "RELEASE-2027.01.01-wd5y-r7.md" "auto-unchecks" "2027.01.01-wd5y-r7 release note auto-unchecks"
Check-Contains "RELEASE-2027.01.01-wd5y-r7.md" "schema remains" "2027.01.01-wd5y-r7 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r8.md" "2.1.1.8" "2027.01.01-wd5y-r8 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r8.md" "WD5Y overlay item" "2027.01.01-wd5y-r8 release note WD5Y overlay item"
Check-Contains "RELEASE-2027.01.01-wd5y-r8.md" "Smooth" "2027.01.01-wd5y-r8 release note Smooth trackbar"
Check-Contains "RELEASE-2027.01.01-wd5y-r8.md" "exit script" "2027.01.01-wd5y-r8 release note exit script"
Check-Contains "RELEASE-2027.01.01-wd5y-r8.md" "schema remains" "2027.01.01-wd5y-r8 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r9.md" "2.1.1.9" "2027.01.01-wd5y-r9 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r9.md" "WD5Y overlay item" "2027.01.01-wd5y-r9 release note WD5Y overlay item"
Check-Contains "RELEASE-2027.01.01-wd5y-r9.md" "one-shot arm token" "2027.01.01-wd5y-r9 release note one-shot arm token"
Check-Contains "RELEASE-2027.01.01-wd5y-r9.md" "forced 31" "2027.01.01-wd5y-r9 release note Single Cal forced 31"
Check-Contains "RELEASE-2027.01.01-wd5y-r9.md" "schema remains" "2027.01.01-wd5y-r9 release note schema"
Check-Contains "RELEASE-2027.01.01-wd5y-r10.md" "2.1.1.10" "2027.01.01-wd5y-r10 release note MSI version"
Check-Contains "RELEASE-2027.01.01-wd5y-r10.md" "WD5Y overlay item" "2027.01.01-wd5y-r10 release note WD5Y overlay item"
Check-Contains "RELEASE-2027.01.01-wd5y-r10.md" "late/early UI control" "2027.01.01-wd5y-r10 release note late binding"
Check-Contains "RELEASE-2027.01.01-wd5y-r10.md" "schema remains" "2027.01.01-wd5y-r10 release note schema"
Check-Contains "RELEASE-2027.01.02-wd5y.md" "2.1.2.0" "2027.01.02-wd5y release note MSI version"
Check-Contains "RELEASE-2027.01.02-wd5y.md" "WD5Y overlay" "2027.01.02-wd5y release note WD5Y overlay"
Check-Contains "RELEASE-2027.01.02-wd5y.md" "no new Thetis commits" "2027.01.02-wd5y release note Thetis unchanged"
Check-Contains "RELEASE-2027.01.02-wd5y.md" "1c16883f9" "2027.01.02-wd5y release note waterfall port"
Check-Contains "RELEASE-2027.01.02-wd5y.md" "eede013ff" "2027.01.02-wd5y release note P2 port"
Check-Contains "RELEASE-2027.01.02-wd5y.md" "1dda102f3" "2027.01.02-wd5y release note meter port"
Check-Contains "RELEASE-2027.01.02-wd5y.md" "schema remains" "2027.01.02-wd5y release note schema"
Check-Contains "overlay/INVENTORY.md" "presentSpectrumDirectly" "Late-bound spectrum present protected WD5Y marker"
Check-Contains "overlay/INVENTORY.md" "m_pendingRxRateKhz" "P2 pending rate protected WD5Y marker"
Check-Contains "overlay/INVENTORY.md" "windowsMeterStackResizes" "Windows meter stack protected WD5Y marker"
Check-Contains "src/gui/SpectrumDirectPresent.cpp" "presentSpectrumDirectly" "Spectrum direct present implementation"
Check-Contains "src/gui/SpectrumDirectPresent.h" "WindowRefreshGovernor" "Window refresh governor declaration"
Check-Contains "src/gui/spectrum/WaterfallCatchUp.h" "kSlowFrameMs" "Slow-frame waterfall pacing"
Check-Contains "src/gui/spectrum/WaterfallCatchUp.h" "kTickerRowHoldMs" "Ticker row hold timing"
Check-Contains "src/gui/spectrum/WaterfallTicker.h" "void tick(qint64 slotMs)" "Ticker due-time signal"
Check-Contains "src/core/P2RadioConnection.h" "m_pendingRxRateKhz" "P2 pending RX rate field"
Check-Contains "tests/tst_p2_ddc_mask_ownership.cpp" "firstReceiverPacket" "P2 first receiver packet test"
Check-Contains "tests/tst_spectrum_direct_present.cpp" "presentSpectrumDirectly" "Spectrum direct present test"
Check-Contains "tests/tst_waterfall_catchup.cpp" "fastRowsKeepTheirSpeedInASlowWindow" "Slow-frame waterfall test"
Check-Contains "tests/tst_container_content_host_native.cpp" "windowsMeterStackResizes" "Windows meter stack test"
Check-Contains "overlay/INVENTORY.md" "bindPureSignal" "Late-bound PureSignal form protected WD5Y marker"
Check-Contains "overlay/INVENTORY.md" "syncImd3ButtonsFromCoordinator" "Late-bound TxApplet IMD3 protected WD5Y marker"
Check-Contains "overlay/INVENTORY.md" "lateBoundCoordinatorSyncsImd3CheckboxAfterConstruction" "Late-bound form test protected WD5Y marker"
Check-Contains "src/gui/PsForm.cpp" "bindPureSignal" "PsForm late-bound coordinator helper"
Check-Contains "src/gui/PsForm.cpp" "m_pureSignalWired" "PsForm late-bound wiring guard"
Check-Contains "src/gui/applets/TxApplet.cpp" "syncImd3ButtonsFromCoordinator" "TxApplet IMD3 button sync helper"
Check-Contains "src/gui/applets/TxApplet.h" "m_imd3ButtonConnection" "TxApplet late-bound IMD3 connection"
Check-Contains "src/gui/applets/PureSignalApplet.cpp" "m_model->pureSignal()" "PureSignal applet existing coordinator pickup"
Check-Contains "tests/tst_psform.cpp" "lateBoundCoordinatorSyncsImd3CheckboxAfterConstruction" "Late-bound PsForm regression test"
Check-Contains "tests/tst_applet_ps_wiring.cpp" "imd3ButtonsFollowCoordinatorWhenLateBoundOrConstructedAfterReady" "Late-bound applet IMD3 regression test"
Check-Contains "overlay/INVENTORY.md" "KeepBestImd3Correction" "Best-correction protected WD5Y marker"
Check-Contains "overlay/INVENTORY.md" "operatorAttOnTxValue" "Single-Cal operator TX ATT protected WD5Y marker"
Check-Contains "overlay/INVENTORY.md" "isForced31TxAttActive" "Forced-31 state protected WD5Y marker"
Check-Contains "overlay/INVENTORY.md" "explicitly armed by operator check" "One-shot arm-token protected WD5Y marker"
Check-Contains "src/core/StepAttenuatorController.cpp" "operatorAttOnTxValue" "Operator TX ATT helper"
Check-Contains "src/core/StepAttenuatorController.cpp" "isForced31TxAttActive" "Forced-31 state helper"
Check-Contains "src/core/StepAttenuatorController.cpp" "m_preForce31TxAttValid" "Pre-force-31 TX ATT memory"
Check-Contains "src/core/PureSignal.cpp" "explicitly armed by operator check" "Explicit Auto-tune arm logging"
Check-Contains "src/core/PureSignal.cpp" "consuming one-shot arm" "One-shot arm consumption marker"
Check-Contains "src/core/PureSignal.cpp" "IMD3 auto-tune preference cleared for one-shot completion" "One-shot completion clear marker"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "imd3AutoTune_completedSweepStaysDisarmedAcrossTwoToneReactivation" "One-shot two-tone reactivation regression test"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "keepBestCorrection_singleCalForced31PreservesAndRestoresBest" "Keep-best Single-Cal forced-31 regression test"
Check-Contains "tests/tst_step_att_tx_path.cpp" "operatorAttOnTxValue" "Step-ATT operator TX ATT test marker"
Check-Contains "docs/manual/18-puresignal-diversity.md" "transient forced value does not clear Keep-best" "Keep-best Single-Cal manual guidance"
Check-Contains "overlay/INVENTORY.md" "kPanadapterSmoothingProfiles" "Smooth trackbar protected WD5Y marker"
Check-Contains "overlay/INVENTORY.md" "m_stopRun" "Exit script protected WD5Y marker"
Check-Contains "src/core/PureSignal.cpp" "ensureImd3MeasurementsShownForAutoTune" "Auto-tune IMD3 measurement auto-enable"
Check-Contains "src/core/PureSignal.cpp" "IMD3 measurements/overlay" "Auto-enable notation"
Check-Contains "src/gui/SpectrumOverlayPanel.cpp" "DisplayPanadapterSmoothing" "Display pill Smooth trackbar row"
Check-Contains "src/gui/DisplayPillWiring.cpp" "smoothingRequested" "Smooth trackbar wiring"
Check-Contains "src/gui/MainWindow.cpp" "applySmoothing" "Smooth trackbar window hook"
Check-Contains "src/gui/ScriptRunner.cpp" "m_stopRun" "Exit script once-per-exit guard"
Check-Contains "src/gui/ScriptRunner.cpp" "Exit script started" "Exit script logging"
Check-Contains "src/gui/MainWindow.cpp" "runStopScript" "Exit script called early in closeEvent"
Check-Contains "tests/tst_script_runner.cpp" "stopScriptRunsOncePerAppExit" "Exit script once-per-exit test"
Check-Contains "docs/manual/10-customize.md" "panadapter smoothing trackbar" "Smooth trackbar manual guidance"
Check-Contains "docs/manual/18-puresignal-diversity.md" "IMD3 measurement/overlay button is off" "Auto-enable manual guidance"
Check-Contains "overlay/INVENTORY.md" "disarmImd3AutoTuneAfterSweep" "One-shot Auto-tune protected WD5Y marker"
Check-Contains "src/core/PureSignal.cpp" "disarmImd3AutoTuneAfterSweep" "One-shot Auto-tune disarm helper"
Check-Contains "src/core/PureSignal.cpp" "Auto-tune unchecked" "One-shot Auto-tune outcome notation"
Check-Contains "src/gui/PsForm.cpp" "one sweep; auto-unchecks" "One-shot Auto-tune visible checkbox notation"
Check-Contains "docs/manual/18-puresignal-diversity.md" "Auto-tune IMD3 (one sweep; auto-unchecks)" "One-shot Auto-tune manual notation"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "imd3AutoTune_oneShotUnchecksAndRequiresFreshCheckForAnotherSweep" "One-shot Auto-tune coordinator test"
Check-Contains "tests/tst_psform.cpp" "auto-unchecks" "One-shot Auto-tune form notation test"
Check-Contains "third_party/wdsp/src/ps3_abi.h" "CapturePSCorrectionSnapshot" "Native best-correction snapshot ABI"
Check-Contains "third_party/wdsp/src/calcc.c" "RestorePSCorrectionSnapshot" "Native best-correction restore"
Check-Contains "src/core/TxChannel.cpp" "capturePsBestCorrectionSnapshot" "TxChannel snapshot wrapper"
Check-Contains "src/core/PureSignal.cpp" "bestCorrectionGatesOk" "Best-correction safety gates"
Check-Contains "src/core/PureSignal.cpp" "kBestCorrectionRegressMarginDb" "Best-correction regression margin"
Check-Contains "src/core/PureSignal.cpp" "Restored best correction" "Best-correction restore status"
Check-Contains "src/models/PureSignalSettings.cpp" "KeepBestImd3Correction" "Best-correction persisted setting"
Check-Contains "src/gui/PsForm.cpp" "chkPSKeepBestImd3" "Best-correction checkbox"
Check-Contains "src/gui/PsForm.cpp" "lblPSBestCorrectionStatus" "Best-correction status label"
Check-Contains "docs/manual/18-puresignal-diversity.md" "Keep best IMD3 correction" "Best-correction manual guidance"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "keepBestCorrection_storesUpdatesRestoresAndClearsOnConditionChange" "Best-correction coordinator test"
Check-Contains "src/gui/PsForm.cpp" "lblPSDemandModeNote" "Demand-mode low-power UI note"
Check-Contains "src/gui/PsForm.cpp" "low power (for example 5 W)" "Demand-mode low-power note wording"
Check-Contains "src/gui/PsForm.cpp" "minimum TX ATT" "Demand-mode note describes low-power refinement"
Check-Contains "tests/tst_psform.cpp" "lblPSDemandModeNote" "Demand-mode note form test"
Check-Contains "src/core/PureSignal.cpp" "shouldRefineDemandLowFeedback" "Demand-mode low-feedback refinement predicate"
Check-Contains "src/core/PureSignal.cpp" "kDemandLowFeedbackRefineMaxPasses" "Demand-mode bounded refinement cap"
Check-Contains "src/core/PureSignal.cpp" "external PA changed" "Demand-mode xPA trigger reason"
Check-Contains "src/models/RadioModel.cpp" "noteDemandExternalPaChanged" "RadioModel wires xPA changes into PureSignal"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "demandMode_lowFeedbackAtMinimumAttRefinesButStaysBounded" "Low-feedback refinement test"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "demandMode_externalPaChangeTriggersCalibration" "xPA demand trigger test"
Check-Contains "src/core/PureSignal.cpp" "autoAttFreshAttempt" "StayOn keeps PS pipeline for fresh AutoAtt attempt"
Check-Contains "src/core/PureSignal.cpp" "m_aaState != AutoAttenuateState::Monitor || m_aaCancelPending" "StayOn holds pipeline while AutoAtt transaction active"
Check-Contains "src/models/RadioModel.cpp" "rxStepAttOffsetDbForSlice" "Step-ATT offset per slice"
Check-Contains "src/models/RadioModel.cpp" "rxStepAttOffsetDbForStream" "Step-ATT offset per stream"
Check-Contains "src/gui/SpectrumWidget.cpp" "m_rxStepAttOffsetDb" "Panadapter step-ATT follow"
Check-Contains "src/gui/SpectrumWidget.cpp" "rxNoiseFloorDisplayFloorDbmForMeter" "Displayed pan floor for S-meter alignment"
Check-Contains "src/core/meters/SliceMeterPump.cpp" "setDisplayFloorSource" "S-meter display-floor source"
Check-Contains "src/core/meters/SliceMeterPump.cpp" "shapedDisplayDbmToFloor" "S-meter floor alignment shaper"
Check-Contains "src/gui/MainWindow.cpp" "setDisplayFloorSource" "Panadapter floor to S-meter pump wiring"
Check-Contains "src/gui/MainWindow.cpp" "setRxStepAttOffsetDb" "Panadapter step-ATT wiring"
Check-Contains "tests/tst_rx_noise_floor.cpp" "floorAlignmentShaping" "Floor alignment shaper test"
Check-Contains "tests/tst_smeter_signal_maxbin.cpp" "rxNoiseFloorAlignsMetersToPanFloorAndFollowsAtt" "Pan-floor/ATT S-meter alignment test"
Check-Contains "src/gui/RemoteMediaController.cpp" "askAgainForViewsNowCovered" "Remote pan refused-redraw fix"
Check-Contains "src/core/session/StationClient.cpp" "coreReceiverOf" "Core receiver readback for remote pan fix"
Check-Contains "src/gui/roundtable/RoundtableWindow.cpp" "RoundtableWire::bandOf" "Roundtable frequency band grouping"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "demandMode_rearmsAfterUnkeyReset" "PS-A demand re-arm regression test"
Check-Contains "src/core/PureSignal.cpp" "MOX keyed" "PS-A demand key-down re-arm"
Check-Contains "src/gui/PureSignalInstruments.h" "setTxAttStatus" "PureSignal applet TX ATT readout method"
Check-Contains "src/gui/applets/PureSignalApplet.cpp" "setTxAttStatus" "PureSignal applet TX ATT readout wiring"
Check-Contains "src/gui/MoxDisplayController.cpp" "m_showIMDMeasurements = false" "IMD3 measurement startup-off state"
Check-Contains "tests/tst_applet_ps_wiring.cpp" "pureSignalApplet_autoAttReadoutFollowsEngagementAndSettings" "Applet TX ATT readout regression test"
Check-Contains "tests/tst_imd_rail_controls.cpp" "savedMeasurementsPreferenceIsNotRestoredAtStartup" "IMD3 startup-off regression test"
Check-Contains "src/core/StepAttenuatorController.cpp" "PS-A start refresh" "Safe TX ATT readback refresh at PS-A start"
Check-Contains "src/core/StepAttenuatorController.cpp" "persist the settled per-band TX ATT" "Settled TX ATT save after unkey"
Check-Contains "third_party/wdsp/src/calcc.c" "publish_display_failure" "WD5Y PS failed-calculation display publication"
Check-Contains "third_party/wdsp/src/calcc.c" "display_published" "WD5Y PS success/failure display branch"
Check-Contains "src/core/dsp/Ps3Snapshot.h" "calibrationPassed" "PS fit pass/fail summary"
Check-Contains "src/gui/AmpViewWindow.cpp" "Fit: FAIL" "AmpView fit failure flag"
Check-Contains "src/gui/AmpViewWindow.cpp" "Fit: PASS" "AmpView fit pass flag"
Check-Contains "src/gui/PsForm.cpp" "lblPSFitStatus" "Main PureSignal Bench fit flag"
Check-Contains "src/gui/PsForm.cpp" "Fit: PASS" "Main PureSignal Bench fit pass flag"
Check-Contains "src/models/PureSignalSettings.h" "recalibrateOnlyWhenNeeded" "PS-A demand-mode setting"
Check-Contains "src/gui/PsForm.cpp" "chkPSRecalOnlyWhenNeeded" "PS-A demand-mode checkbox"
Check-Contains "src/core/PureSignal.cpp" "requestDemandCalibration" "PS-A demand-mode coordinator trigger"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "demandMode_holdsCorrectionUntilDeterministicTrigger" "PS-A demand-mode coordinator test"
Check-Contains "tests/tst_ps3_lifecycle.cpp" "realWdspFailedCalculationPublishesAmpViewSamples" "WDSP failed display copy regression test"
Check-Contains "tests/tst_ampview_window.cpp" "displayStatusShowsFitPassFailFromNativeInfo" "AmpView pass/fail flag regression test"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "autoAttentionTick_anvelinaDefaultMatchesThetis31To20" "PS Anvelina default Auto-Attenuate regression test"
Check-Contains "RELEASE-2026.12.27-wd5y.md" "100 ms Auto-Attenuate" "2026.12.27 release note Auto-Att settle"
Check-Contains "RELEASE-2026.12.27-wd5y.md" "0 Hz EQ" "2026.12.27 release note EQ 0 Hz guard"
Check-Contains "RELEASE-2026.12.26-wd5y.md" "Upstream features retained" "2026.12.26 release note preserved"
Check-Contains "RELEASE-2026.12.24-wd5y.md" "PureSignal 3.0 fine-tuning" "2026.12.24 release note preserved"
Check-Contains "src/core/PureSignal.cpp" "m_aaSettleTimer" "PS 100 ms Auto-Att settle"
Check-Contains "src/core/PureSignal.cpp" "m_singleAttempted" "PS single-cal attempt tracking"
Check-Contains "src/core/PureSignal.cpp" "probable severe overdrive" "PS severe overdrive warning"
Check-Contains "src/core/PureSignal.cpp" "top bucket" "PS top-bucket warning"
Check-Contains "src/core/PureSignal.cpp" "m_fileOperationTimer" "PS file-op timeout"
Check-Contains "src/gui/PsForm.cpp" "lblPSAppliedDelay" "PS applied-delay UI"
Check-Contains "src/core/wdsp_api.h" "SetTXAEQCurve" "EQ safe TX curve declaration"
Check-Contains "src/core/wdsp_api.h" "SetRXAEQCurve" "EQ safe RX curve declaration"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "singleCal_staleAppliedDoesNotCompleteAndLresetFails" "PS strict single-cal regression test"
Check-Contains "tests/tst_wdsp210_cfc_compat.cpp" "zeroHzEqProfileProducesFiniteAudio" "EQ 0 Hz finite audio test"
Check-Contains "src/core/PureSignal.cpp" "RecalibratingWinner" "PS auto-tune winner recalibration state"
Check-Contains "src/core/PureSignal.cpp" "completeImd3AutoTuneRecalibration" "PS auto-tune fresh winner completion"
Check-Contains "src/core/PureSignal.cpp" "imd3AutoTuneAdjustedSettings" "PS auto-tune adjusted-item list"
Check-Contains "src/gui/PsForm.cpp" "refreshImd3AutoTuneHighlights" "PS auto-tune yellow highlight"
Check-Contains "src/gui/PsForm.cpp" "btnPSSaveTuning" "PS save tuning action"
Check-Contains "src/gui/PsForm.cpp" "showAutoTuneTestSteps" "PS Manual/Auto test steps button"
Check-Contains "src/gui/PsForm.cpp" "btnPSAutoTuneSteps" "PS Manual/Auto test steps button object"
Check-Contains "tests/tst_puresignal_coordinator.cpp" "imd3AutoTune_ignoresStaleCorrectionsAppliedWhileAwaitingFreshCalibration" "PS auto-tune stale-state regression test"
Check-Contains "tests/tst_psform.cpp" "imd3AutoTuneHighlightsAdjustedTuningAndSaveButtonPersists" "PS auto-tune highlight/save form test"
Check-Contains "src/gui/SpectrumWidget.cpp" "const WfRowColorMap rowColorMap = wfRowColorMap();" "recalled waterfall rows resolve palette once per row"
Check-Contains "tests/tst_smeter_widget_face.cpp" "roundingAtS9" "S9 rounding regression test"
Check-Contains "third_party/wdsp/src/main.c" "SetEvent (ch[channel].iob.p->Evt_MainExited);" "WDSP exit publication order fix"
Check-Contains "third_party/wdsp/src/calcc.c" "partial TX setup may have no IQC" "WDSP partial PureSignal teardown guard"
Check-Contains "third_party/wdsp/src/impulse_cache.c" "load_impulse_buckets" "WDSP interrupted-save impulse cache recovery"
Check-Contains "tests/tst_pa_reading_smoother.cpp" "radioModelKeepsRawTelemetry" "PA model raw telemetry test"
Check-Contains "tests/tst_pa_reading_smoother.cpp" "burstPaintsLatestAndKeepsTheMinimumInterval" "PA row display pacing test"
Check-Exists "docs/architecture/2026-12-21-wdsp-2.2.0-upstream-integration-task.md" "separate task for upstream WDSP 2.2.0 integration features"
Check-Contains "docs/architecture/2026-12-21-wdsp-2.2.0-upstream-integration-task.md" "All four bundled NNR models" "separate task covers four NNR models"
Check-Contains "docs/architecture/2026-12-21-wdsp-2.2.0-upstream-integration-task.md" "Adaptive broadband / floor nulling controls" "separate task covers nulling controls"
Check-Contains "docs/architecture/2026-12-21-wdsp-2.2.0-upstream-integration-task.md" "Status: **Complete**" "PR #916 integration task complete"
Check-Contains "src/core/ControlRanges.h" "Voice Standard" "PR #916 voice/CW NNR model choices"
Check-Contains "src/core/ControlRanges.h" "CW Standard" "PR #916 CW NNR model choices"
Check-Contains "src/models/SliceModel.h" "autoAgcFloorCalDb" "WD5Y Auto AGC floor calibration retained"
Check-Contains "src/models/SliceModel.h" "nnrDspLoadPercent" "WD5Y measured NNR DSP load retained"
Check-Contains "src/models/TransmitModel.h" "txAudioCheckEnabled" "WD5Y TX audio check state retained"
Check-Contains "third_party/wdsp/src/nnr.c" "SetRXANNRPosition" "PR #916 NNR position setter"
Check-Contains "third_party/wdsp/src/cfcomp.c" "NereusCopyCfcProfile" "PR #916 CFC profile probe"
Check-Contains "third_party/wdsp/src/wcpAGC.c" "NereusAlcTruePeak" "PR #916 true-peak ALC probe"
Check-Contains "src/core/WdspEngine.cpp" "configureAutoNull" "PR #916 broadband nulling control"
Check-Contains "src/core/session/SessionCommandDispatcher.cpp" "diversity.setAutoNull" "PR #916 diversity control v2 command"
Check-Contains "src/core/session/MirrorPolicy.cpp" "nnrDspLoadPercent" "WD5Y NNR DSP load mirror entry"
Check-Contains "src/core/session/MirrorPolicy.cpp" "txAudioCheckEnabled" "WD5Y TX audio check mirror entry"
Check-Contains "tests/tst_wdsp_nnr.cpp" "slowCallsNameTheNnrModelThatRan" "PR #916 NNR model slow-call test"
Check-Contains "tests/tst_diversity_control.cpp" "remoteAutoNullNegotiatesAndRestoresManualMix" "PR #916 remote auto-null test"
Check-Contains "tests/tst_wdsp_channel_shutdown.cpp" "WDSPGetTestLiveAtExit" "PR #916 live-bit-at-exit test"
Check-Exists "docs/architecture/wdsp220-verification/source-manifest.csv" "PR #916 WDSP 2.2.0 source manifest"
Check-Exists "RELEASE-2026.12.20-wd5y.md" "2026.12.20 release note kept"
Check-Contains "RELEASE-2026.12.20-wd5y.md" "WDSP 2.2.0" "2026.12.20 release note WDSP 2.2.0 upgrade"
Check-Contains "RELEASE-2026.12.20-wd5y.md" "Adaptive/Automatic Nulling" "2026.12.20 release note adaptive nulling"
Check-Contains "RELEASE-2026.12.20-wd5y.md" "PureSignal" "2026.12.20 release note PureSignal improvements"
Check-Contains "RELEASE-2026.12.20-wd5y.md" "384 kHz" "2026.12.20 release note Broadcast FM 384 kHz"
Check-Contains "RELEASE-2026.12.20-wd5y.md" "Half-band Resampler" "2026.12.20 release note Half-band Resampler"
Check-Contains "RELEASE-2026.12.20-wd5y.md" "portability" "2026.12.20 release note cross-platform portability"
Check-Contains "third_party/wdsp/src/anull.c" "SetEXTANULLRun" "WDSP 2.2.0 adaptive nulling source present"
Check-Contains "third_party/wdsp/src/wdsp_platform.h" "WDSP_INTERNAL" "WDSP 2.2.0 platform header present"
Check-Contains "third_party/wdsp/src/wdsp.h" "WDSP_API" "WDSP 2.2.0 public API macro present"
Check-Contains "third_party/wdsp/src/wdsp.h" "GetEXTANULL" "WDSP 2.2.0 public header present"
Check-Contains "third_party/wdsp/src/version.c" "220" "WDSP version 220"
Check-Contains "CHANGELOG.md" "WDSP 2.2.0" "CHANGELOG records WDSP 2.2.0 upgrade"
Check-Contains "RELEASE-2026.12.20-wd5y.md" "Post-release WD5Y overlay addition" "2026.12.20 release note Signal / Max Bin addendum"
Check-Contains "src/gui/SMeterWidget.cpp" "Signal / Max Bin" "S-meter right-click Signal / Max Bin mode"
Check-Contains "src/gui/SMeterWidget.cpp" "RxMode::SignalMaxBin" "S-meter SignalMaxBin mode"
Check-Contains "src/gui/SpectrumWidget.cpp" "hybridDbmInPassband" "Signal / Max Bin in-filter hybrid reading"
Check-Contains "src/gui/SpectrumWidget.cpp" "measureHybridSignal" "Signal / Max Bin linear outside-band noise estimate"
Check-Contains "src/gui/SpectrumWidget.cpp" "updateHybridPeakForOwnPassband" "Signal / Max Bin frame-rate peak hold"
Check-Contains "src/gui/SpectrumWidget.cpp" "kHybridPeakDecayDbPerSec" "Signal / Max Bin peak release rate"
Check-Contains "src/gui/SpectrumWidget.cpp" "kHybridNoiseSigmas" "Signal / Max Bin noise significance gate"
Check-Contains "src/gui/meters/MeterPoller.cpp" "already returns calibrated antenna" "Signal / Max Bin single RX offset"
Check-Contains "src/gui/meters/MeterPoller.cpp" "pollAdaptedSMeter" "Signal / Max Bin meter polling"
Check-Contains "src/core/meters/SliceMeterPump.cpp" "MeterSource::SignalMaxBin" "Signal / Max Bin flag pump"
Check-Contains "src/core/meters/SliceMeterPump.cpp" "documented fallback" "Signal / Max Bin flag Max Bin fallback"
Check-Exists "tests/tst_smeter_signal_maxbin.cpp" "Signal / Max Bin reference-signal test"
Check-Contains "tests/tst_smeter_signal_maxbin.cpp" "trueMinus73DbmCarrierReadsS9" "Signal / Max Bin true -73 dBm S9 alignment test"
Check-Contains "tests/tst_smeter_signal_maxbin.cpp" "quietBandKeepsExactMaxBinFloor" "Signal / Max Bin quiet-band Max Bin floor test"
Check-Contains "tests/tst_smeter_signal_maxbin.cpp" "burstReachesAndHoldsTruePeak" "Signal / Max Bin peak-response test"
Check-Contains "tests/tst_smeter_signal_maxbin.cpp" "kHybridPeakDecayDbPerSec" "Signal / Max Bin peak release covered by test"
Check-Contains "tests/CMakeLists.txt" "nereus_add_test(tst_smeter_signal_maxbin)" "Signal / Max Bin reference-signal test registered"
Check-Contains "docs/manual/10-customize.md" "fast attack and 10 dB/s release" "manual documents Signal / Max Bin peak response"
Check-Contains "docs/manual/17-hardware-antennas-calibration.md" "S9 = -73 dBm" "manual documents true -73 dBm level calibration reference"
Check-Contains "CHANGELOG.md" "tst_smeter_signal_maxbin.cpp" "CHANGELOG records Signal / Max Bin reference test"
Check-Contains "third_party/wdsp/src/nbp.c" "int getMp_nbp" "WDSP 2.2.0 test-build getMp_nbp accessor"
Check-Contains "third_party/wdsp/src/nbp.h" "extern int getMp_nbp" "WDSP 2.2.0 test-build getMp_nbp declaration"
Check-Contains "src/core/TxChannel.cpp" "getMp_nbp(rxa" "TxChannel test helper uses getMp_nbp"
Check-Contains "src/core/TxChannel.cpp" "getMp_bandpass(txa" "TxChannel test helper uses getMp_bandpass"
Check-Contains "RELEASE-2026.12.19-wd5y.md" "PaReadingSmoother" "2026.12.19 release note PA smoothing"
Check-Contains "RELEASE-2026.12.19-wd5y.md" "Text and text box items" "2026.12.19 release note text items"
Check-Exists "overlay/UPSTREAM-PR.md" "upstream PR notes"
Check-Contains "overlay/UPSTREAM-PR.md" "Overlay groups" "upstream PR group map"
Check-Contains "WD5Y-README.md" "49005f8ae" "WD5Y README records upstream 2026.12.2 merge"
Check-Contains "RELEASE-2026.12.19-wd5y.md" "49005f8ae" "release note records upstream 2026.12.2 merge"
Check-Contains "overlay/UPSTREAM-PR.md" "Upstream merged in 2026.12.19" "PR guide records upstream 2026.12.2 merge"
Check-Contains "src/gui/containers/ContainerManager.cpp" "placeNewCanvasPanel" "upstream 2026.12.2 placeNewCanvasPanel kept"
Check-Contains "src/gui/containers/ContainerManager.cpp" "!placedBelow && (d.dockMode != DockMode::PanelDocked || !edgeMode())" "upstream single-pass placement and WD5Y strip guard combined"
Check-Contains "src/gui/containers/ContainerContentHost.cpp" "restoreFitted" "WD5Y fill-height preserved through 2026.12.2 merge"
Check-Contains "src/gui/MainWindow.cpp" "HelperApps.h" "WD5Y helper includes preserved after merge"
Check-Contains "src/gui/meters/MeterWidget.cpp" "m_readingHold && isNoMeterReading(value)" "WD5Y reading hold preserved after merge"
Check-Contains "src/gui/meters/presets/CompositePresetItem.cpp" "applyHeldPowerValues" "WD5Y held power values preserved after merge"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "Restore legacy canvas" "WD5Y restore legacy canvas kept after merge"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "setTabGroups" "upstream 2026.12.2 tab groups adopted"
Check-Contains "src/gui/containers/ContainerSettingsDialog.cpp" "m_fitDock" "upstream 2026.12.2 fit-to-dock option adopted"

# --- overlay patch series ---------------------------------------------------
$patches = Get-ChildItem (Join-Path $root "overlay\patches") -Filter "*.patch" -ErrorAction SilentlyContinue
if (-not $patches) {
    $failures.Add("overlay patch series missing")
} else {
    $all = ($patches | ForEach-Object { Get-Content $_.FullName -Raw }) -join "`n"
    foreach ($needle in @("Auto-Calibrate Sequence", "m_autoCalPanel", "onAutoCalWatchdog",
                          "openLinearizationPopup", "refreshAdjustTargets", "m_linearPointButtons",
                          "selectLinearPoint", "applyAutoCalGain", "PaAutoCal/PowerSource",
                          "m_loaded", "WaveNodeSwrTest", "containerWaveNodeSwrTest",
                          "setLocalOverride", "outboundQueued", "SWR TRIPPED",
                          "containerWaveNodeExciterTxProtect",
                          "containerWaveNodeExciterTuneBypass",
                          "Helpers/WaveNodeAnvelinaTxProtect",
                          "Helpers/WaveNodeAnvelinaTuneBypass",
                          "updateWaveNodeExciterProtect", "waveNodeSwrProtectEngaged",
                          "setWaveNodeExciterBlocked", "m_waveNodeExciterBlocked",
                          "setFitTextToItem", "fitSwapFont", "m_fitTextToItem",
                          "setAnchorWidthPx", "applyWidthSizing", "anchorWidthPx",
                          "containerAnchorWidth", "setWidthAnchorAlongGroup",
                          "groupWidthAnchorRequested", "setGroupWidthAnchored",
                          "isAnchoredChild", "Anchor widths of all pallets",
                          "WaveNodeItemsDialog", "waveNodeItemsCatalog", "waveNodeItemsMmio",
                          "addFaceEntry", "removeFaceEntry", "WAVENODEFACE",
                          "readoutsDismissed", "waveNodeItemsRequested",
                          "waveNodeTempPlaced", "temperatureItemPlaced",
                          "temperatureCelsiusTwin", "temperatureTwinName",
                          "pollStageGuards", "stageGuardTrimDb",
                          "m_rxEqBadgeRow->isHidden()", "refreshStageGuardGroup",
                          "setRxPanelGuardTrimDb",
                          "Audio/RxEq/ShowAudio", "Audio/TxEq/ShowAudio", "cfc/showAudio",
                          "RXAGetaSipF", "TXAGetaSipF",
                          "Anvelina DX Outputs", "AnvelinaDxOutputs",
                          "Yury (EU2AV)", "Aivars",
                          "dxMaskFor", "ExtendedPins", "oc/dx/mode",
                          "Extended OC pins", "ocAnvelinaDxModeExtended",
                          "setAnvelinaDxPinsVisible", "composedOcExtrasByte",
                          "setOcExtrasExtended", "bandOutputsExtras",
                          "PaReadingSmoother", "PaRowDisplay", "restartPaRow",
                          "kPaintInterval{100}",
                          "tst_pa_reading_smoother", "Text box",
                          "waveNodeItemsEdit", "editFaceEntryText",
                          "styleOverlay", "Edit text / box",
                          "VERSION 2027.01.02", "RELEASE-2026.12.27-wd5y.md",
                          "RELEASE-2026.12.27-wd5y-r2.md",
                          "RELEASE-2026.12.27-wd5y-r3.md",
                          "RELEASE-2026.12.29-wd5y.md",
                          "RELEASE-2026.12.29-wd5y-r2.md",
                          "RELEASE-2026.12.29-wd5y-r3.md",
                          "RELEASE-2026.12.29-wd5y-r4.md",
                          "RELEASE-2026.12.29-wd5y-r5.md",
                          "RELEASE-2026.12.29-wd5y-r6.md",
                          "RELEASE-2026.12.29-wd5y-r7.md",
                          "RELEASE-2026.12.29-wd5y-r8.md",
                          "RELEASE-2026.12.29-wd5y-r9.md",
                          "RELEASE-2026.12.29-wd5y-r10.md",
                          "publish_display_failure", "display_published",
                          "calibrationPassed", "Fit: PASS", "Fit: FAIL",
                          "lblPSFitStatus", "recalibrateOnlyWhenNeeded",
                          "chkPSRecalOnlyWhenNeeded", "requestDemandCalibration",
                          "demandMode_holdsCorrectionUntilDeterministicTrigger",
                          "setTxAttStatus", "m_showIMDMeasurements = false",
                          "pureSignalApplet_autoAttReadoutFollowsEngagementAndSettings",
                          "savedMeasurementsPreferenceIsNotRestoredAtStartup",
                          "PS-A start refresh", "persist the settled per-band TX ATT",
                          "RELEASE-2026.12.29-wd5y-r11.md",
                          "RELEASE-2027.01.01-wd5y.md",
                          "RELEASE-2027.01.01-wd5y-r1.md",
                          "RELEASE-2027.01.01-wd5y-r2.md",
                          "RELEASE-2027.01.01-wd5y-r3.md",
                          "RELEASE-2027.01.01-wd5y-r4.md",
                          "RELEASE-2027.01.01-wd5y-r5.md",
                          "RELEASE-2027.01.01-wd5y-r6.md",
                          "RELEASE-2027.01.01-wd5y-r7.md",
                          "RELEASE-2027.01.01-wd5y-r8.md",
                          "RELEASE-2027.01.01-wd5y-r9.md",
                          "RELEASE-2027.01.01-wd5y-r10.md",
                          "RELEASE-2027.01.02-wd5y.md",
                          "presentSpectrumDirectly",
                          "WindowRefreshGovernor",
                          "kTickerRowHoldMs",
                          "kSlowFrameMs",
                          "m_pendingRxRateKhz",
                          "firstReceiverPacket",
                          "windowsMeterStackResizes",
                          "bindPureSignal",
                          "m_pureSignalWired",
                          "syncImd3ButtonsFromCoordinator",
                          "m_imd3ButtonConnection",
                          "lateBoundCoordinatorSyncsImd3CheckboxAfterConstruction",
                          "imd3ButtonsFollowCoordinatorWhenLateBoundOrConstructedAfterReady",
                          "operatorAttOnTxValue",
                          "isForced31TxAttActive",
                          "m_preForce31TxAttValid",
                          "imd3AutoTune_completedSweepStaysDisarmedAcrossTwoToneReactivation",
                          "keepBestCorrection_singleCalForced31PreservesAndRestoresBest",
                          "ensureImd3MeasurementsShownForAutoTune",
                          "DisplayPanadapterSmoothing",
                          "kPanadapterSmoothingProfiles",
                          "smoothingRequested",
                          "applySmoothing",
                          "m_stopRun",
                          "stopScriptRunsOncePerAppExit",
                          "disarmImd3AutoTuneAfterSweep",
                          "m_autoTuneAutoDisarming",
                          "one sweep; auto-unchecks",
                          "Auto-tune unchecked",
                          "imd3AutoTune_oneShotUnchecksAndRequiresFreshCheckForAnotherSweep",
                          "CapturePSCorrectionSnapshot",
                          "RestorePSCorrectionSnapshot",
                          "keepBestImd3Correction",
                          "KeepBestImd3Correction",
                          "bestCorrectionGatesOk",
                          "kBestCorrectionRegressMarginDb",
                          "Restored best correction",
                          "capturePsBestCorrectionSnapshot",
                          "chkPSKeepBestImd3",
                          "lblPSBestCorrectionStatus",
                          "keepBestCorrection_storesUpdatesRestoresAndClearsOnConditionChange",
                          "Keep best IMD3 correction",
                          "lblPSDemandModeNote",
                          "low power (for example 5 W)",
                          "shouldRefineDemandLowFeedback",
                          "kDemandLowFeedbackRefineMaxPasses",
                          "noteDemandExternalPaChanged",
                          "external PA changed",
                          "demandMode_lowFeedbackAtMinimumAttRefinesButStaysBounded",
                          "demandMode_externalPaChangeTriggersCalibration",
                          "autoAttentionTick_stayOnKeepsPipelineUntilResetAcknowledged",
                          "autoAttFreshAttempt",
                          "floorAlignmentShaping",
                          "rxNoiseFloorAlignsMetersToPanFloorAndFollowsAtt",
                          "rxStepAttOffsetDbForSlice", "setDisplayFloorSource",
                          "rxNoiseFloorDisplayFloorDbmForMeter",
                          "demandMode_rearmsAfterUnkeyReset", "MOX keyed",
                          "askAgainForViewsNowCovered", "coreReceiverOf",
                          "RoundtableWire::bandOf",
                          "realWdspFailedCalculationPublishesAmpViewSamples",
                          "displayStatusShowsFitPassFailFromNativeInfo",
                          "autoAttentionTick_anvelinaDefaultMatchesThetis31To20",
                          "RELEASE-2026.12.26-wd5y.md",
                          "RELEASE-2026.12.24-wd5y.md", "WDSP 2.2.0",
                          "Signal / Max Bin", "hybridDbmInPassband",
                          "tst_smeter_signal_maxbin", "measureHybridSignal",
                          "kHybridPeakDecayDbPerSec", "outside-passband",
                          "getMp_nbp", "getMp_bandpass",
                          "wfRowColorMap", "roundingAtS9", "load_impulse_buckets",
                          "SetRXANNRPosition", "NereusCopyCfcProfile", "NereusAlcTruePeak",
                          "configureAutoNull", "diversity.setAutoNull",
                          "autoAgcFloorCalDb", "nnrDspLoadPercent", "txAudioCheckEnabled",
                          "Voice Standard", "CW Standard", "WDSPGetTestLiveAtExit",
                          "remoteAutoNullNegotiatesAndRestoresManualMix", "source-manifest.csv",
                          "49005f8ae", "placeNewCanvasPanel", "setTabGroups",
                          "m_fitDock", "applyHeldPowerValues", "restoreFitted",
                          "SetPSEMAAlpha", "SetPSStabilize", "SetPSPinMode",
                          "SetPSIntsAndSpi", "SetPSOutlierSigma", "SetPSEQEnable",
                          "SetPSDCBEnable", "ResetPSAdvancedParams",
                          "feedbackTargetLevel", "feedbackThresholdScale",
                          "pureSignalFeedbackTargetOffsetForModel",
                          "feedbackTargetOffsetDb", "chkPSStbl", "comboPSTint",
                          "udPSFBTargetOffset", "tuningSettersReachNativeEngineAndResetToStock",
                          "PureSignal 3.0 fine-tuning (2026-12-24)",
                          "Warren Pratt, NR0V", "Yurij (EU2AV)",
                          "imd3AutoTuneEnabled", "chkPSImd3AutoTune",
                          "reportImd3Measurement", "manual/auto Auto-tune IMD3")) {
        $checks++
        if (-not $all.Contains($needle)) {
            $failures.Add("overlay patch series lacks '$needle'")
        }
    }
    Check-Contains "overlay\patches\0011-setup-and-dialogs.patch" "PaSetupPages.cpp" "PA Gain in group 0011"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "containerWaveNodeSwrTest" "SWR test settings in group 0002"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "containerWaveNodeExciterTxProtect" "Anvelina protect settings in group 0002"
    Check-Contains "overlay\patches\0003-wavenode.patch" "WaveNodeSwrTest" "SWR test interface in group 0003"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "setLocalOverride" "SWR test MMIO override in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "updateWaveNodeExciterProtect" "Anvelina protect interlock in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "setWaveNodeExciterBlocked" "Anvelina exciter gate in group 0009"
    Check-Contains "overlay\patches\0003-wavenode.patch" "setFitTextToItem" "per-item fit enable in group 0003"
    Check-Contains "overlay\patches\0010-meters-and-presets.patch" "fitSwapFont" "per-item fit font in group 0010"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "containerAnchorWidth" "width anchor settings in group 0002"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "applyWidthSizing" "width anchor sizing in group 0002"
    Check-Contains "overlay\patches\0003-wavenode.patch" "WaveNodeItemsDialog" "WaveNode items dialog in group 0003"
    Check-Contains "overlay\patches\0003-wavenode.patch" "addFaceEntry" "WaveNode add item in group 0003"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "waveNodeItemsRequested" "WaveNode items menu action in group 0002"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "PaRowDisplay" "PA tile per-window listener in group 0008"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "PaRowDisplay" "PA tile display pacer in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "class PaReadingSmoother" "PA reading smoother in group 0015"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_pa_reading_smoother" "PA reading smoother test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "roundingAtS9" "S9 rounding test in group 0012"
    Check-Contains "overlay\patches\0013-third-party.patch" "load_impulse_buckets" "WDSP impulse cache recovery in group 0013"
    Check-Contains "overlay\patches\0013-third-party.patch" "partial TX setup may have no IQC" "WDSP PureSignal teardown guard in group 0013"
    Check-Contains "overlay\patches\0003-wavenode.patch" "editFaceEntryText" "WaveNode text/box edit in group 0003"
    Check-Contains "overlay\patches\0003-wavenode.patch" "Text box" "WaveNode Text box catalog in group 0003"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "styleOverlay" "Container Text/Text box preset in group 0002"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "Edit text / box" "Container quick text/box edit in group 0002"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "VERSION 2027.01.02" "2027.01.02 version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.27-wd5y.md" "2026.12.27 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.27-wd5y-r2.md" "2026.12.27-wd5y-r2 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.27-wd5y-r3.md" "2026.12.27-wd5y-r3 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.29-wd5y.md" "2026.12.29-wd5y release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.26-wd5y.md" "2026.12.26 release note kept in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.24-wd5y.md" "2026.12.24 release note kept in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.21-wd5y.md" "2026.12.21 release note kept in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.20-wd5y.md" "2026.12.20 release note kept in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "49005f8ae" "2026.12.2 merge recorded in group 0001"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "placeNewCanvasPanel" "upstream placeNewCanvasPanel in group 0002"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "setTabGroups" "upstream tab groups in group 0002"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "m_fitDock" "upstream fit-to-dock in group 0002"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "HelperApps.h" "WD5Y helper includes in group 0008"
    Check-Contains "overlay\patches\0010-meters-and-presets.patch" "applyHeldPowerValues" "WD5Y held power values in group 0010"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "measureHybridSignal" "Signal / Max Bin linear peak hybrid in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "kHybridPeakDecayDbPerSec" "Signal / Max Bin peak hold in group 0015"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_smeter_signal_maxbin" "Signal / Max Bin reference test in group 0012"
    Check-Contains "overlay\patches\0007-audio-and-dsp.patch" "getMp_nbp(rxa" "WDSP 2.2.0 test-build RX getter in group 0007"
    Check-Contains "overlay\patches\0007-audio-and-dsp.patch" "getMp_bandpass(txa" "WDSP 2.2.0 test-build TX getter in group 0007"
    Check-Contains "overlay\patches\0013-third-party.patch" "getMp_nbp" "WDSP 2.2.0 test-build getter in group 0013"
    Check-Contains "overlay\patches\0013-third-party.patch" "SetRXANNRPosition" "PR #916 NNR position setter in group 0013"
    Check-Contains "overlay\patches\0013-third-party.patch" "NereusCopyCfcProfile" "PR #916 CFC probe in group 0013"
    Check-Contains "overlay\patches\0013-third-party.patch" "NereusAlcTruePeak" "PR #916 true-peak ALC probe in group 0013"
    Check-Contains "overlay\patches\0013-third-party.patch" "WDSPGetTestLiveAtExit" "PR #916 live-bit-at-exit helper in group 0013"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "configureAutoNull" "PR #916 broadband nulling in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "diversity.setAutoNull" "PR #916 diversity control v2 command in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "autoAgcFloorCalDb" "WD5Y Auto AGC floor calibration in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "txAudioCheckEnabled" "WD5Y TX audio check state in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "remoteAutoNullNegotiatesAndRestoresManualMix" "PR #916 remote auto-null test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_wdsp210_cfc_compat" "PR #916 CFC/true-peak compatibility test in group 0012"
    Check-Contains "overlay\patches\0013-third-party.patch" "SetPSEMAAlpha" "WD5Y PS tuning setters in group 0013"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "feedbackTargetLevel" "WD5Y PS feedback target helper in group 0009"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "chkPSStbl" "WD5Y PS tuning window controls in group 0015"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "Warren Pratt" "WD5Y PS tuning attribution in group 0001"
    Check-Contains "overlay\patches\0014-docs.patch" "source-manifest.csv" "PR #916 source manifest in group 0014"
    Check-Contains "overlay\patches\0012-tests.patch" "imd3AutoTune_sweepsCandidatesAppliesBestAndKeepsAutoCalPreference" "WD5Y PS auto-tune test in group 0012"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "reportImd3Measurement" "WD5Y PS auto-tune coordinator in group 0009"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "chkPSImd3AutoTune" "WD5Y PS auto-tune GUI in group 0015"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "completeImd3AutoTuneRecalibration" "WD5Y PS auto-tune winner recalibration fix in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "imd3AutoTuneAdjustedSettings" "WD5Y PS auto-tune adjusted-item tracking in group 0009"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "refreshImd3AutoTuneHighlights" "WD5Y PS auto-tune yellow highlight in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "btnPSSaveTuning" "WD5Y PS save tuning button in group 0015"
    Check-Contains "overlay\patches\0012-tests.patch" "imd3AutoTune_ignoresStaleCorrectionsAppliedWhileAwaitingFreshCalibration" "WD5Y PS auto-tune stale-state regression test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "imd3AutoTuneHighlightsAdjustedTuningAndSaveButtonPersists" "WD5Y PS auto-tune highlight/save test in group 0012"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "m_aaSettleTimer" "Thetis 2.10.4 PS Auto-Att settle in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "probable severe overdrive" "Thetis 2.10.4 PS overdrive warning in group 0009"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "lblPSAppliedDelay" "Thetis 2.10.4 PS applied delay in group 0015"
    Check-Contains "overlay\patches\0007-audio-and-dsp.patch" "SetTXAEQCurve" "Thetis 2.10.4 EQ 0 Hz guard in group 0007"
    Check-Contains "overlay\patches\0012-tests.patch" "zeroHzEqProfileProducesFiniteAudio" "Thetis 2.10.4 EQ 0 Hz regression in group 0012"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "Richard Samphire" "Thetis 2.10.4 attribution in group 0001"
    # --- Upstream branch review update (2026.12.27-wd5y-r2) ------------------
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.27-wd5y-r2" "Upstream-merge display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.27.2" "Upstream-merge MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "NereusDllExports.ps1" "Complete MSVC DLL export helper in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "claude/rel-20261203-phone-6ba5c9" "Upstream branch review note in group 0001"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "RecordingDiskWatch" "Recording background disk watch in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "RecordingLimiter" "Pre-PureSignal voice recording limiter in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "consumeMonitor" "Restored recording monitor wiring in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "wireTxDrive" "P1 >61.44 MHz drive gate in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "kRitXitLimitHz" "RIT/XIT 10 kHz clamp in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_p1_no_drive_above_hf" "P1 >61.44 MHz refusal test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_wdsp_recovery" "WDSP recovery regression test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_tx_monitor_tap" "Pre-PureSignal monitor tap test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_settings_schema_v11_migration" "Settings schema v11 migration test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_recordings_link" "Recordings link test registration in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "FakeMatcherAudioBus" "Remote audio Wi-Fi stall matcher test in group 0012"
    # --- Thetis dev20 and upstream review update (2026.12.27-wd5y-r3) ------
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.27-wd5y-r3" "r3 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.27.3" "r3 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "NereusSDRCoreFirewall" "Background Core firewall rule in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "Thetis v2.10.4 dev20" "Thetis dev20 review note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "Thetis MW0LGE-dev20" "Thetis dev20 profile adaptation in group 0001"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "profileFilePath" "Per-profile spot logs in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "Mic_Source" "VAX mic source profile round trip in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "devicesListeningThroughRelay" "Antenna routing guard kept in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_spot_log_profile" "Per-profile spot log test in group 0012"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "closingCutsChildConnectionsToTheWindow" "MainWindow teardown test in group 0008"
    # --- Thetis dev21/dev22 hybrid and 2026-12-29 upstream update ------------
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r8" "2026.12.29-wd5y-r8 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.8" "2026.12.29-wd5y-r8 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r7" "2026.12.29-wd5y-r7 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.7" "2026.12.29-wd5y-r7 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r6" "2026.12.29-wd5y-r6 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.6" "2026.12.29-wd5y-r6 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r5" "2026.12.29-wd5y-r5 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.5" "2026.12.29-wd5y-r5 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r4" "2026.12.29-wd5y-r4 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.4" "2026.12.29-wd5y-r4 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r3" "2026.12.29-wd5y-r3 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.3" "2026.12.29-wd5y-r3 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r2" "2026.12.29-wd5y-r2 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.2" "2026.12.29-wd5y-r2 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y" "2026.12.29 hybrid display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.1" "2026.12.29 hybrid MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "Thetis v2.10.4 dev22" "Thetis dev22 review note in group 0001"
    Check-Contains "overlay\patches\0007-audio-and-dsp.patch" "kAudioChainNoReadingDb" "Audio Chain no-reading dash in group 0007"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "txChannelChanged" "TX meter reconnect signal in group 0008"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "keepSpeakerStartVolume" "First-run speaker level in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "wireIdFromHex" "Remote CW hex identity in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "setOutputLines" "CAT serial switch lines in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "MW0LGE-dev21" "OrionMKII BPF2 visibility in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "HeldEditPause" "CAT callback model-deletion safety in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_tx_meters_reconnect" "TX meter reconnect test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "dividerRightClickOrDoubleClick_evensSplit" "Display divider reset test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "offsetsPastTheLimitStopThereWithoutAnError" "CAT RIT/XIT limit test in group 0012"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "Thetis dev22 grip reset" "Display divider reset in group 0015"
    # --- 2026.12.29-wd5y-r2 receive-only RX Noise Floor mode ---------------
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RX Noise Floor" "RX Noise Floor release note in group 0001"
    Check-Contains "overlay\patches\0006-rx-tx-applets.patch" "showNflPopup" "NFL right-click popup in group 0006"
    Check-Contains "overlay\patches\0011-setup-and-dialogs.patch" "rxNoiseFloorEnabled" "RX Noise Floor setup controls in group 0011"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "setRxNoiseFloorDisplay" "Panadapter noise-floor shaping wiring in group 0008"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "RxNoiseFloor" "RX Noise Floor engine in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "RxNoiseFloorDepthDb" "RX Noise Floor per-receiver settings in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "tst_rx_noise_floor" "RX Noise Floor test in group 0012"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "setRxNoiseFloorDisplay" "Panadapter display shaping in group 0015"
    # --- 2026.12.29-wd5y-r5 Signal / Max Bin S-meter floor ------------------
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "rawPeakDbmInPassband" "Raw pre-shaped Max Bin measurement in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "m_rxNoiseFloorRawPixels" "Raw trace copy for noise-floor measurement in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "m_rxNoiseFloorHybridBands" "Signal / Max Bin per-band hybrid floor tracking in group 0015"
    Check-Contains "overlay\patches\0012-tests.patch" "rxNoiseFloorShapingLowersHybridAndMaxBinFloor" "Signal / Max Bin RX Noise Floor shaping test in group 0012"
    # --- 2026.12.29-wd5y-r6 per-band adaptive RX Noise Floor ----------------
    Check-Contains "overlay\patches\0009-models-and-core.patch" "kBandRelearnRiseDbPerSec" "Per-band audio noise-floor relearn in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "rxStationPresent" "Station gate protection for meter floors in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "meterFloorKey" "Per-slice-and-band S-meter floors in group 0009"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "m_rxNoiseFloorPeakBands" "Per-band Max Bin noise floors in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "traceFloorDbm" "Band-wide noise anchor for S-meter floors in group 0015"
    Check-Contains "overlay\patches\0012-tests.patch" "perBandFloorIsRememberedAndFollowsNoiseChange" "Per-band audio floor test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "rxNoiseFloorBandMemoryIsSeparateAndCarrierIsCalibrated" "Per-band S-meter floor and calibration test in group 0012"
    # --- 2026.12.29-wd5y-r7 persisted per-band RX Noise Floor baselines -----
    Check-Contains "overlay\patches\0009-models-and-core.patch" "AudioFloorDbfs" "Persisted audio per-band floor key in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "PeakFloorDbm" "Persisted S-meter peak per-band floor key in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "loadMeterFloor" "Load S-meter per-band floor helper in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "seedBandFloorDb" "Audio per-band floor seed in group 0009"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "HybridFloorDbm" "Persisted hybrid per-band floor key in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "setRxNoiseFloorPersistenceEnabled" "Persisted panadapter floor toggle in group 0015"
    Check-Contains "overlay\patches\0012-tests.patch" "perBandFloorSeedsAndReadsBack" "Per-band audio floor persistence accessor test in group 0012"
    # --- 2026.12.29-wd5y-r8 stock Thetis Auto-Attenuate target ---------------
    Check-Contains "overlay\patches\0009-models-and-core.patch" "Keep 0 for every model" "Stock 0 dB feedback target default in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "autoAttentionTick_anvelinaDefaultMatchesThetis31To20" "Anvelina 31-to-20 Auto-Attenuate regression test in group 0012"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "Default is 0 dB, matching Thetis" "Opt-in feedback offset tooltip in group 0015"
    # --- 2026.12.29-wd5y-r9 AmpView failure visibility ----------------------
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r9" "2026.12.29-wd5y-r9 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.9" "2026.12.29-wd5y-r9 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.29-wd5y-r9.md" "2026.12.29-wd5y-r9 release note in group 0001"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "calibrationPassed" "PS fit pass/fail summary in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "recalibrateOnlyWhenNeeded" "PS-A demand-mode setting in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "requestDemandCalibration" "PS-A demand-mode trigger in group 0009"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "chkPSRecalOnlyWhenNeeded" "PS-A demand-mode checkbox in group 0015"
    Check-Contains "overlay\patches\0012-tests.patch" "realWdspFailedCalculationPublishesAmpViewSamples" "WDSP failed display regression test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "displayStatusShowsFitPassFailFromNativeInfo" "AmpView pass/fail flag test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "demandMode_holdsCorrectionUntilDeterministicTrigger" "PS-A demand-mode test in group 0012"
    Check-Contains "overlay\patches\0013-third-party.patch" "publish_display_failure" "WD5Y failed-calculation display publication in group 0013"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "Fit: FAIL" "AmpView fit failure flag in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "lblPSFitStatus" "Main PureSignal Bench fit flag in group 0015"
    # --- 2026.12.29-wd5y-r10 TX ATT readout and IMD3 startup consistency ----
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r10" "2026.12.29-wd5y-r10 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.10" "2026.12.29-wd5y-r10 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.29-wd5y-r10.md" "2026.12.29-wd5y-r10 release note in group 0001"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "PS-A start refresh" "Safe TX ATT readback refresh in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "persist the settled per-band TX ATT" "Settled TX ATT save in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "pureSignalApplet_autoAttReadoutFollowsEngagementAndSettings" "Applet TX ATT readout test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "savedMeasurementsPreferenceIsNotRestoredAtStartup" "IMD3 startup-off test in group 0012"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "setTxAttStatus" "Applet TX ATT readout in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "m_showIMDMeasurements = false" "IMD3 startup-off controller in group 0015"
    # --- 2026.12.29-wd5y-r11 PS-A demand mode re-arm fix --------------------
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2026.12.29-wd5y-r11" "2026.12.29-wd5y-r11 display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "1.12.29.11" "2026.12.29-wd5y-r11 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2026.12.29-wd5y-r11.md" "2026.12.29-wd5y-r11 release note in group 0001"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "MOX keyed" "Demand mode key-down re-arm in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "demandMode_rearmsAfterUnkeyReset" "Demand mode re-arm test in group 0012"
    # --- 2027.01.01-wd5y upstream hybrid sync ------------------------------
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2027.01.01-wd5y" "2027.01.01-wd5y display version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.0" "2027.01.01-wd5y MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y.md" "2027.01.01-wd5y release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r1.md" "2027.01.01-wd5y-r1 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.1" "2027.01.01-wd5y-r1 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r2.md" "2027.01.01-wd5y-r2 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.2" "2027.01.01-wd5y-r2 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r3.md" "2027.01.01-wd5y-r3 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.3" "2027.01.01-wd5y-r3 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r4.md" "2027.01.01-wd5y-r4 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.4" "2027.01.01-wd5y-r4 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r5.md" "2027.01.01-wd5y-r5 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.5" "2027.01.01-wd5y-r5 MSI version in group 0001"
    Check-Contains "overlay\patches\0012-tests.patch" "lblPSDemandModeNote" "Demand-mode note test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "demandMode_lowFeedbackAtMinimumAttRefinesButStaysBounded" "Demand-mode low-feedback refinement test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "demandMode_externalPaChangeTriggersCalibration" "Demand-mode xPA trigger test in group 0012"
    Check-Contains "overlay\patches\0014-docs.patch" "At low power (for example 5 W)" "Demand-mode low-power manual note in group 0014"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "lblPSDemandModeNote" "Demand-mode low-power UI note in group 0015"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "shouldRefineDemandLowFeedback" "Demand-mode low-feedback refinement in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "noteDemandExternalPaChanged" "Demand-mode xPA trigger wiring in group 0009"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r6.md" "2027.01.01-wd5y-r6 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.6" "2027.01.01-wd5y-r6 MSI version in group 0001"
    Check-Contains "overlay\patches\0007-audio-and-dsp.patch" "capturePsBestCorrectionSnapshot" "Best-correction TxChannel wrapper in group 0007"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "bestCorrectionGatesOk" "Best-correction safety gates in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "KeepBestImd3Correction" "Best-correction setting in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "keepBestCorrection_storesUpdatesRestoresAndClearsOnConditionChange" "Best-correction coordinator test in group 0012"
    Check-Contains "overlay\patches\0013-third-party.patch" "CapturePSCorrectionSnapshot" "Best-correction native snapshot ABI in group 0013"
    Check-Contains "overlay\patches\0014-docs.patch" "Keep best IMD3 correction" "Best-correction manual guidance in group 0014"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "chkPSKeepBestImd3" "Best-correction checkbox in group 0015"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r8.md" "2027.01.01-wd5y-r8 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.8" "2027.01.01-wd5y-r8 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r9.md" "2027.01.01-wd5y-r9 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.9" "2027.01.01-wd5y-r9 MSI version in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r10.md" "2027.01.01-wd5y-r10 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.10" "2027.01.01-wd5y-r10 MSI version in group 0001"
    Check-Contains "overlay\patches\0006-rx-tx-applets.patch" "syncImd3ButtonsFromCoordinator" "TxApplet late-bound IMD3 sync in group 0006"
    Check-Contains "overlay\patches\0006-rx-tx-applets.patch" "m_imd3ButtonConnection" "TxApplet late-bound connection in group 0006"
    Check-Contains "overlay\patches\0012-tests.patch" "lateBoundCoordinatorSyncsImd3CheckboxAfterConstruction" "Late-bound PsForm test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "imd3ButtonsFollowCoordinatorWhenLateBoundOrConstructedAfterReady" "Late-bound applet test in group 0012"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "bindPureSignal" "PsForm late-bound helper in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "m_pureSignalWired" "PsForm late-bound guard in group 0015"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.02-wd5y.md" "2027.01.02-wd5y release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.2.0" "2027.01.02-wd5y MSI version in group 0001"
    Check-Contains "overlay\patches\0002-containers-and-workspace.patch" "WA_NativeWindow" "Windows meter stack compositing in group 0002"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "m_pendingRxRateKhz" "P2 pending rate in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "firstReceiverPacket" "P2 first packet test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "windowsMeterStackResizes" "Windows meter stack test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "fastRowsKeepTheirSpeedInASlowWindow" "Slow-frame waterfall test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "presentSpectrumDirectly" "Spectrum direct present test in group 0012"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "SpectrumDirectPresent.cpp" "Spectrum direct present source in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "presentSpectrumDirectly" "Spectrum direct present hook in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "kTickerRowHoldMs" "Ticker row hold timing in group 0015"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "operatorAttOnTxValue" "Operator TX ATT helper in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "isForced31TxAttActive" "Forced-31 state helper in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "explicitly armed by operator check" "Explicit Auto-tune arm in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "imd3AutoTune_completedSweepStaysDisarmedAcrossTwoToneReactivation" "One-shot two-tone reactivation test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "keepBestCorrection_singleCalForced31PreservesAndRestoresBest" "Keep-best forced-31 test in group 0012"
    Check-Contains "overlay\patches\0005-helpers-and-scripts.patch" "m_stopRun" "Exit script idempotence in group 0005"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "applySmoothing" "Smooth trackbar window hook in group 0008"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "runStopScript" "Exit script early closeEvent call in group 0008"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "ensureImd3MeasurementsShownForAutoTune" "Auto-tune IMD3 auto-enable in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "stopScriptRunsOncePerAppExit" "Exit script test in group 0012"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "DisplayPanadapterSmoothing" "Smooth trackbar in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "smoothingRequested" "Smooth trackbar wiring in group 0015"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "RELEASE-2027.01.01-wd5y-r7.md" "2027.01.01-wd5y-r7 release note in group 0001"
    Check-Contains "overlay\patches\0001-version-and-packaging.patch" "2.1.1.7" "2027.01.01-wd5y-r7 MSI version in group 0001"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "disarmImd3AutoTuneAfterSweep" "One-shot Auto-tune disarm helper in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "Auto-tune unchecked" "One-shot Auto-tune outcome notation in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "imd3AutoTune_oneShotUnchecksAndRequiresFreshCheckForAnotherSweep" "One-shot Auto-tune coordinator test in group 0012"
    Check-Contains "overlay\patches\0014-docs.patch" "Auto-tune IMD3 (one sweep; auto-unchecks)" "One-shot Auto-tune manual notation in group 0014"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "one sweep; auto-unchecks" "One-shot Auto-tune checkbox notation in group 0015"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "autoAttFreshAttempt" "StayOn AutoAtt pipeline hold in group 0009"
    Check-Contains "overlay\patches\0012-tests.patch" "autoAttentionTick_stayOnKeepsPipelineUntilResetAcknowledged" "AutoAtt StayOn reset handshake regression in group 0012"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "rxStepAttOffsetDbForSlice" "Step-ATT offset per slice in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "setDisplayFloorSource" "S-meter display-floor source in group 0009"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "shapedDisplayDbmToFloor" "S-meter floor alignment shaper in group 0009"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "setRxStepAttOffsetDb" "Window panadapter step-ATT wiring in group 0008"
    Check-Contains "overlay\patches\0008-chrome-and-status.patch" "setDisplayFloorSource" "Window S-meter floor wiring in group 0008"
    Check-Contains "overlay\patches\0012-tests.patch" "floorAlignmentShaping" "Floor alignment shaper test in group 0012"
    Check-Contains "overlay\patches\0012-tests.patch" "rxNoiseFloorAlignsMetersToPanFloorAndFollowsAtt" "Pan-floor/ATT S-meter alignment test in group 0012"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "rxNoiseFloorDisplayFloorDbmForMeter" "Panadapter displayed floor helper in group 0015"
    Check-Contains "overlay\patches\0009-models-and-core.patch" "coreReceiverOf" "Remote pan core receiver readback in group 0009"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "askAgainForViewsNowCovered" "Remote pan refused-redraw fix in group 0015"
    Check-Contains "overlay\patches\0015-misc-gui-and-root.patch" "RoundtableWire::bandOf" "Roundtable frequency band grouping in group 0015"
    Check-Contains "overlay\patches\0012-tests.patch" "aViewRefusedBeforeTheReceiverMovedIsAskedForAgain" "Remote pan refused-redraw test in group 0012"
}

if ($failures.Count -eq 0) {
    Write-Host "WD5Y overlay verification passed ($checks checks)." -ForegroundColor Green
    exit 0
}
Write-Host "WD5Y overlay verification FAILED ($($failures.Count) of $checks checks):" -ForegroundColor Red
foreach ($f in $failures) { Write-Host "  - $f" -ForegroundColor Red }
exit 1
