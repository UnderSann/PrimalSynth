#include "MidiArea.h"

MidiArea::MidiArea(MidiManager* midiManager, QWidget *parent)
    : QWidget(parent), midiManager(midiManager)
{
    setupUI();
    refreshPorts();
}

MidiArea::~MidiArea()
{
}

void MidiArea::setupUI()
{
    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 5, 10, 5);
    mainLayout->setSpacing(10);

    // MIDI Input label
    mainLayout->addWidget(new QLabel("MIDI Input:"));

    // Port selection combo
    midiPortCombo = new QComboBox(this);
    midiPortCombo->setMinimumWidth(200);
    midiPortCombo->setToolTip("Select MIDI input device");
    connect(midiPortCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MidiArea::onPortSelected);
    mainLayout->addWidget(midiPortCombo);

    // Refresh button
    refreshButton = new QPushButton("Refresh", this);
    refreshButton->setToolTip("Refresh MIDI devices list");
    connect(refreshButton, &QPushButton::clicked, this, &MidiArea::onRefreshClicked);
    mainLayout->addWidget(refreshButton);

    // Status label
    statusLabel = new QLabel("No MIDI device selected", this);
    statusLabel->setStyleSheet("color: gray; font-style: italic;");
    mainLayout->addWidget(statusLabel);

    mainLayout->addStretch();
}

void MidiArea::refreshPorts()
{
    if (!midiManager) {
        updateStatus("MIDI manager not available");
        return;
    }

    // Save current selection
    QString currentSelection = midiPortCombo->currentText();

    midiPortCombo->clear();
    midiPortCombo->addItem("No MIDI Input", -1);

    QStringList ports = midiManager->getAvailablePorts();
    for (int i = 0; i < ports.size(); i++) {
        midiPortCombo->addItem(ports[i], i);
    }

    if (ports.isEmpty()) {
        updateStatus("No MIDI devices found");
        midiPortCombo->setCurrentIndex(0);
    } else {
        updateStatus(QString("Found %1 MIDI device(s)").arg(ports.size()));

        // Try to restore previous selection
        int index = midiPortCombo->findText(currentSelection);
        if (index >= 0) {
            midiPortCombo->setCurrentIndex(index);
        } else if (!ports.isEmpty()) {
            // Auto-select first available port
            midiPortCombo->setCurrentIndex(1); // 0 = "No MIDI Input", 1 = first port
        }
    }
}

void MidiArea::onPortSelected(int index)
{
    if (!midiManager) return;

    // Get port number from combo box data
    int portNumber = midiPortCombo->itemData(index).toInt();

    if (portNumber == -1) { // "No MIDI Input"
        midiManager->closePort();
        updateStatus("MIDI input disabled");
        emit midiDisconnected();
        return;
    }

    // Close current port and open new one
    midiManager->closePort();
    if (midiManager->openPort(static_cast<unsigned int>(portNumber))) {
        QString portName = midiPortCombo->currentText();
        updateStatus("Connected: " + portName);
        emit midiConnected(portName);
    } else {
        updateStatus("Failed to connect");
        emit midiError("Failed to connect to MIDI device");
        // Revert to "No MIDI Input"
        midiPortCombo->setCurrentIndex(0);
    }
}

void MidiArea::onRefreshClicked()
{
    refreshPorts();
}

void MidiArea::updateStatus(const QString& message)
{
    statusLabel->setText(message);
}
