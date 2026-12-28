#pragma once
#include "ButtonBoxItemEditor.h"

namespace NereusSDR {
class VoiceRecordPlayItem;

class NEREUS_GUI_EXPORT VoiceRecordPlayItemEditor : public ButtonBoxItemEditor {
    Q_OBJECT
public:
    explicit VoiceRecordPlayItemEditor(QWidget* parent = nullptr);
    void setItem(MeterItem* item) override;

private:
    void buildVoiceSpecific();
};

} // namespace NereusSDR
