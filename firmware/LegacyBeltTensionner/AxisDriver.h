#pragma once

#include "src/FastAccelStepper/FastAccelStepper.h"
#include "src/FastAccelStepper/AVRStepperPins.h"

struct AxisSettings {
    int stepperId;
    int hallSensorPin;
    int pulsePin;
    int directionPin;
    int enablePin;
    int totalWorkingRange;
    bool reverseDirection;
    int pullCommandSign;
    int sensorTriggerLevel;
    uint32_t maxSpeed = 24000;
    uint32_t acceleration = 40000;

    AxisSettings(int id, int hall, int pulse, int direction, int enable,
                 int range, bool reverse, int pullSign, int trigger)
        : stepperId(id), hallSensorPin(hall), pulsePin(pulse),
          directionPin(direction), enablePin(enable),
          totalWorkingRange(range), reverseDirection(reverse),
          pullCommandSign(pullSign), sensorTriggerLevel(trigger) {}

    // Legacy commands are signed -32768..32767. Zero is the Hall release point.
    int32_t convertPosition(int32_t signedCommand) const {
        int32_t pull = signedCommand * pullCommandSign;
        if (pull <= 0) return 0;
        if (pull >= 32767) return totalWorkingRange;
        return (pull * totalWorkingRange) / 32767;
    }
};

struct AxisState {
    bool motorEnabled = false;
    bool parking = false;
    bool positiveCommandLogged = false;
    bool negativeCommandLogged = false;
    int32_t targetPosition = -1;
    int32_t queuedPosition = -1;
    unsigned long lastChange = 0;
};

class AxisDriver {
private:
    FastAccelStepper* stepper = nullptr;
    AxisSettings* settings = nullptr;
    AxisState state;

    int readHallSensor() {
        int value = analogRead(settings->hallSensorPin);
        value += analogRead(settings->hallSensorPin);
        value += analogRead(settings->hallSensorPin);
        return abs(value / 3 - 512);
    }

    void log(const String& message) {
        Serial.print(F("M1 "));
        Serial.println(message);
    }

    bool waitForStop(unsigned long timeoutMs) {
        delay(5);  // Let the first step enter the ISR queue, as in the official code.
        unsigned long started = millis();
        while (stepper->isMotorRunning()) {
            if (millis() - started > timeoutMs) return false;
            delay(2);
        }
        return true;
    }

    void disableMotor() {
        if (state.motorEnabled) {
            digitalWrite(settings->enablePin, HIGH);
            state.motorEnabled = false;
            state.targetPosition = -1;
            state.queuedPosition = -1;
            state.parking = false;
            log(F("Disabling motor"));
        }
    }

    void calibrationError(const String& message) {
        // ENA is not physically wired: stop pulse generation as well.
        if (stepper) stepper->forceStopAndNewPosition(0);
        disableMotor();
        while (true) {
            log(message);
            delay(30000);
        }
    }

    void applyRunSpeed() {
        stepper->setSpeedInHz(settings->maxSpeed);
        stepper->setAcceleration(settings->acceleration);
    }

    void calibrate() {
        log(F("Starting stepper calibration"));
        stepper->setSpeedInHz(200);
        stepper->setAcceleration(1000);
        stepper->setCurrentPosition(0);

        // Follow the successful v19 rig sequence: move about 60 degrees away,
        // then reverse and locate the Hall field peak at low speed.
        if (stepper->moveTo(2000) != MOVE_OK || !waitForStop(15000)) {
            calibrationError(F("Calibration ERROR: initial move failed"));
        }
        // At this point the magnet must have left the sensor. This also catches
        // an unpowered driver if the magnet started at the Hall position.
        if (readHallSensor() > settings->sensorTriggerLevel) {
            calibrationError(F("Calibration ERROR: Hall still active after initial move"));
        }
        log(F("Starting Hall search"));
        if (stepper->moveTo(-8000) != MOVE_OK) {
            calibrationError(F("Calibration ERROR: Hall search move rejected"));
        }
        delay(10);

        bool entered = false;
        bool fieldFinished = false;
        int peakValue = 0;
        int32_t entryPosition = 0;
        int32_t peakPosition = 0;
        uint8_t belowCount = 0;
        unsigned long started = millis();
        while (stepper->isMotorRunning()) {
            if (millis() - started > 60000) {
                calibrationError(F("Calibration ERROR: Hall search timeout"));
            }
            const int value = readHallSensor();
            const int32_t position = stepper->getCurrentPosition();
            if (!entered) {
                if (value >= 140) {
                    entered = true;
                    entryPosition = position;
                    peakPosition = position;
                    peakValue = value;
                    log(F("Hall field entered"));
                }
                continue;
            }
            if (value > peakValue) {
                peakValue = value;
                peakPosition = position;
            }
            belowCount = value <= settings->sensorTriggerLevel
                             ? min((int)belowCount + 1, 3) : 0;
            if (belowCount >= 3 || entryPosition - position >= 600) {
                stepper->stopMove();
                fieldFinished = true;
                break;
            }
        }

        if (!entered || peakValue < 150 || !fieldFinished || !waitForStop(8000)) {
            calibrationError(F("Calibration ERROR: Hall peak not found"));
        }
        if (stepper->moveTo(peakPosition) != MOVE_OK || !waitForStop(8000)) {
            calibrationError(F("Calibration ERROR: return to Hall peak failed"));
        }
        int32_t error = stepper->getCurrentPosition() - peakPosition;
        if (error < 0) error = -error;
        const int atPeak = readHallSensor();
        if (error > 2 || atPeak < 130) {
            calibrationError(F("Calibration ERROR: Hall not stable at peak"));
        }

        stepper->forceStopAndNewPosition(0);
        applyRunSpeed();
        state.targetPosition = 0;
        log(F("Calibration successful at Hall release point"));
    }

    void enableMotor() {
        if (state.motorEnabled) return;
        digitalWrite(settings->enablePin, LOW);
        state.motorEnabled = true;
        state.targetPosition = -1;
        state.queuedPosition = -1;
        state.parking = false;
        calibrate();
        state.lastChange = millis();
    }

public:
    String CommandPrefix() { return F("M1 "); }

    void begin(FastAccelStepperEngine* engine, AxisSettings* axisSettings) {
        settings = axisSettings;
        pinMode(settings->hallSensorPin, INPUT);
        pinMode(settings->enablePin, OUTPUT);
        pinMode(settings->directionPin, OUTPUT);
        digitalWrite(settings->enablePin, HIGH);
        stepper = engine->stepperConnectToPin(settings->pulsePin);
        if (!stepper) calibrationError(F("Calibration ERROR: stepper pin unavailable"));
        stepper->setDirectionPin(settings->directionPin, settings->reverseDirection);
        enableMotor();               // Official Legacy plugin expects boot homing.
    }

    void processCommand(String command) {
        command.trim();
        if (command.startsWith(F("speed "))) {
            long requested = command.substring(6).toInt();
            settings->maxSpeed = constrain(requested, 100L, 24000L);
            applyRunSpeed();
            log("Speed set to " + String(settings->maxSpeed));
            return;
        }

        const char* start = command.c_str();
        char* end = nullptr;
        long value = strtol(start, &end, 10);
        while (*end == ' ' || *end == '\r') ++end;
        if (end == start || *end != '\0') return;
        value = constrain(value, -32768L, 32767L);
        int32_t newPosition = settings->convertPosition(value);
        if (value > 0 && !state.positiveCommandLogged) {
            log("First positive command: " + String(value) +
                ", target " + String(newPosition));
            state.positiveCommandLogged = true;
        } else if (value < 0 && !state.negativeCommandLogged) {
            log("First negative command: " + String(value) +
                ", target " + String(newPosition));
            state.negativeCommandLogged = true;
        }
        state.lastChange = millis();
        enableMotor();
        if (state.parking) {
            state.parking = false;
            applyRunSpeed();
        }
        if (newPosition == state.targetPosition) return;

        state.targetPosition = newPosition;
        state.queuedPosition = -1;
        if (!stepper->isMotorRunning() ||
            (stepper->getCurrentPosition() < stepper->targetPos() &&
             stepper->getCurrentPosition() < newPosition) ||
            (stepper->getCurrentPosition() > stepper->targetPos() &&
             stepper->getCurrentPosition() > newPosition)) {
            stepper->moveTo(newPosition);
        } else {
            stepper->stopMove();
            state.queuedPosition = newPosition;
        }
    }

    void loop() {
        if (state.queuedPosition >= 0 && !stepper->isMotorRunning()) {
            stepper->moveTo(state.queuedPosition);
            state.queuedPosition = -1;
        }
        if (state.motorEnabled && millis() - state.lastChange > 65000) {
            if (!state.parking) {
                state.queuedPosition = -1;
                stepper->setSpeedInHz(1200);
                stepper->setAcceleration(3000);
                stepper->moveTo(0);
                state.targetPosition = 0;
                state.parking = true;
                log(F("Parking at Hall release point"));
            } else if (!stepper->isMotorRunning()) {
                disableMotor();
            }
        }
    }
};
