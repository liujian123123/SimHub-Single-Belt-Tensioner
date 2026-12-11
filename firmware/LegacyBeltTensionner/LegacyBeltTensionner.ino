// SimHub legacy Belt tensioner plugin, single-motor adaptation.
// Keep the tested Motion firmware in ../BeltTensionner unchanged.

const int totalWorkingRange = 5000;       // 150 output degrees at 800 steps/rev, 15:1
const int sensorTriggerLevel = 100;       // abs(analogRead(A1) - 512)
const bool sensorTestMode = false;        // true: Hall readings only, no motor motion

// The tested rig pulls counterclockwise from the motor output-shaft end.
const int stepper1_pulsePin = 9;
const int stepper1_directionPin = 3;
const int stepper1_enablePin = 2;         // DM556 ENA is not wired on this rig
const int stepper1_hallSensorPin = A1;
const bool stepper1_reverseDirection = false;

// The Legacy M1 command is signed. Positive commands pull; zero/negative release.
// Change to -1 only if the SimHub brake test shows negative M1 commands.
const int stepper1_pullCommandSign = 1;

#include "src/FastAccelStepper/FastAccelStepper.h"
#include "src/FastAccelStepper/AVRStepperPins.h"
#include "AxisDriver.h"

FastAccelStepperEngine engine = FastAccelStepperEngine();
AxisDriver axisDriver1;
AxisSettings axisSettings1(
    1, stepper1_hallSensorPin, stepper1_pulsePin, stepper1_directionPin,
    stepper1_enablePin, totalWorkingRange, stepper1_reverseDirection,
    stepper1_pullCommandSign, sensorTriggerLevel);

int readHallForTest() {
    int value = analogRead(stepper1_hallSensorPin);
    value += analogRead(stepper1_hallSensorPin);
    value += analogRead(stepper1_hallSensorPin);
    return abs(value / 3 - 512);
}

void setup() {
    Serial.begin(19200);                // Official Legacy text protocol
    Serial.setTimeout(50);
    pinMode(stepper1_hallSensorPin, INPUT);

    if (sensorTestMode) {
        Serial.println(F("Hall test mode; motor off"));
        return;
    }

    Serial.println(F("1 steppers enabled"));
    engine.init();
    axisDriver1.begin(&engine, &axisSettings1);
}

void loop() {
    if (sensorTestMode) {
        const int hall = readHallForTest();
        Serial.print(F("Hall:"));
        Serial.print(hall);
        Serial.print(F(":Triggered:"));
        Serial.println(hall > sensorTriggerLevel ? 1 : 0);
        delay(500);
        return;
    }

    if (Serial.available()) {
        String command = Serial.readStringUntil('\n');
        command.trim();
        if (command.startsWith(axisDriver1.CommandPrefix())) {
            axisDriver1.processCommand(command.substring(3));
        }
        // A second axis is deliberately absent. Ignore any M2 traffic.
    }
    axisDriver1.loop();
}
