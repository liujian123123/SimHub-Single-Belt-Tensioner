#pragma once

#include "src/FastAccelStepper/FastAccelStepper.h"
#include "src/FastAccelStepper/AVRStepperPins.h" // Only required for AVR controllers

#define ZeroOffset 1500

struct AxisSettings {
public:
	int hallSensorPin;
	int pulsePin;
	int directionPin;
	int enablePin;
	int totalWorkingRange;
	bool reverseDirection;
	int stepperId;
	uint32_t maxSpeed = 24000; // official Motion firmware default, pulses per second
	uint32_t acceleration = 40000; // official Motion firmware default, pulses per second squared
	int sensorTriggerLevel = 100;
	bool centerAfterCalibration;
	/// <summary>
	/// Constructor
	/// </summary>
	/// <param name="_motorId"></param>
	/// <param name="_hallSensorPin"></param>
	/// <param name="_pulsePin"></param>
	/// <param name="_dirPin"></param>
	/// <param name="_enablePin"></param>
	/// <param name="_workingRange"></param>
	/// <param name="_reverseDirection"></param>
	AxisSettings(int _stepperId, int _hallSensorPin, int _pulsePin, int _directionPin, int _enablePin, int _totalWorkingRange, bool _reverseDirection, int _sensorTriggerLevel, bool _centerAfterCalibration) {
		stepperId = _stepperId;
		hallSensorPin = _hallSensorPin;
		pulsePin = _pulsePin;
		directionPin = _directionPin;
		enablePin = _enablePin;
		totalWorkingRange = _totalWorkingRange;
		reverseDirection = _reverseDirection;
		sensorTriggerLevel = _sensorTriggerLevel;
		centerAfterCalibration = _centerAfterCalibration;
	}

	/// <summary>
	/// Converts from 0 - 65535 (5000 being the middle) to 0 - working range;
	/// </summary>
	/// <param name="inputPosition">0-65535 position</param>
	/// <returns>Translated position</returns>
	int32_t convertPosition16Bits(uint16_t inputPosition) {
		return (int32_t)constrain(((double)(inputPosition) * (double)totalWorkingRange / (double)65535), 0, totalWorkingRange);
	}
};

struct AxisState {
	bool motorPowered = false;
	int32_t targetPosition = -1;
	unsigned long lastChange = 0;
	unsigned long firstActivity = 0;
	bool finalVelocityApplied = false;
	bool motorReady = false;
	int calibrationPhase = -1;
	unsigned long hallSearchStartedAt = 0;
	int32_t hallEntryPosition = 0;
	int32_t hallPeakPosition = 0;
	int hallPeakValue = 0;
	uint8_t hallBelowCount = 0;
	unsigned long hallPeakReturnStartedAt = 0;
};

class AxisDriver {
private:

	FastAccelStepper* stepper = NULL;
	AxisSettings* axisSettings;
	AxisState axisState = AxisState();
	String logHeader;
	void PrintLog(String message) {
		Serial.print(logHeader);
		Serial.println(message);
	}

	bool EnableMotor() {
		if (!axisState.motorPowered) {
			axisState.motorReady = false;
			axisState.calibrationPhase = 0;
			PrintLog(F("Enabling motor"));
			digitalWrite(axisSettings->enablePin, LOW);
			axisState.motorPowered = true;
			axisState.targetPosition = -1;
			axisState.lastChange = millis();
		}

		UpdateCalibration();

		return axisState.motorReady;
	}

	bool UpdateCalibration() {
		if (axisState.calibrationPhase != -1) {
			axisState.lastChange = millis();
			axisState.motorReady = false;
			Calibrate();
			return true;
		}
		else {
			axisState.motorReady = true;
			return false;
		}
	}

	void DisableMotor() {
		if (axisState.motorPowered) {
			axisState.motorReady = false;
			PrintLog(F("Disabling motor"));
			digitalWrite(axisSettings->enablePin, HIGH);
			axisState.motorPowered = false;
			axisState.targetPosition = -1;
			axisState.calibrationPhase = -1;
		}
		axisState.firstActivity = 0;
	}

	void calibrationErrorDeath(String message) {
		// Intentionnal dead end
		// ENA is not wired on this rig: stop the timer pulses as well.
		if (stepper) stepper->forceStop();
		while (true) {
			DisableMotor();
			PrintLog(message);
			delay(30000);
		}
	}

	void Calibrate() {
		if (axisState.calibrationPhase == 0) {
			PrintLog(F("Starting stepper calibration"));

			stepper->setSpeedInHz(200);
			stepper->setAcceleration(1000);
			stepper->setCurrentPosition(0);
			stepper->moveTo(2000);
			axisState.calibrationPhase = 1;
		}

		if (axisState.calibrationPhase == 1) {
			if (!stepper->isRunning()) {
				PrintLog(F("Initial move finished"));
				axisState.calibrationPhase = 2;
			}
		}

		if (axisState.calibrationPhase == 2) {
			PrintLog(F("Starting calibration"));
			// Preserve the official Hall search, but cap failed-search travel
			// within one clear output-shaft revolution on this 15:1 gearbox.
			int8_t result = stepper->moveTo(-8000);
			if (result != MOVE_OK) {
				calibrationErrorDeath("Calibration ERROR, reverse move rejected: " + String(result));
			}
			axisState.hallSearchStartedAt = millis();
			axisState.calibrationPhase = 3;
			delay(10);
		}

		if (axisState.calibrationPhase == 3) {
			int val = ReadHallSensor();
			if (val > axisSettings->sensorTriggerLevel) {
				PrintLog(F("Hall active at reverse-search start; continuing to locate peak"));
			}
			axisState.calibrationPhase = 4;
		}

		if (axisState.calibrationPhase == 4) {
			int val = ReadHallSensor();
			if (stepper->isRunning()) {
				// Enter only after a strong reading. The edge near 100 was
				// unstable on the measured OH49E, while the true peak was 260.
				if (val >= 140) {
					axisState.hallEntryPosition = stepper->getCurrentPosition();
					axisState.hallPeakPosition = axisState.hallEntryPosition;
					axisState.hallPeakValue = val;
					axisState.hallBelowCount = 0;
					axisState.calibrationPhase = 5;
					PrintLog("Hall field entered: " + String(val));
				}
			}
			else if (millis() - axisState.hallSearchStartedAt > 1000) {
				calibrationErrorDeath(F("Calibration ERROR, lever not found, please check hardware and reboot device."));
			}
		}

		if (axisState.calibrationPhase == 5) {
			int val = ReadHallSensor();
			int32_t pos = stepper->getCurrentPosition();
			if (val > axisState.hallPeakValue) {
				axisState.hallPeakValue = val;
				axisState.hallPeakPosition = pos;
			}
			if (val <= axisSettings->sensorTriggerLevel) {
				if (axisState.hallBelowCount < 3) axisState.hallBelowCount++;
			}
			else {
				axisState.hallBelowCount = 0;
			}
			// Continue through the field, then return to its measured peak.
			// A 600-pulse cap limits the centering sweep to about 18 degrees.
			if (axisState.hallBelowCount >= 3 ||
				axisState.hallEntryPosition - pos >= 600 ||
				!stepper->isRunning()) {
				if (axisState.hallPeakValue < 150) {
					calibrationErrorDeath("Calibration ERROR, Hall peak too weak: " + String(axisState.hallPeakValue));
				}
				PrintLog("Hall peak " + String(axisState.hallPeakValue) +
					" at step " + String(axisState.hallPeakPosition));
				int8_t result = stepper->moveTo(axisState.hallPeakPosition);
				if (result != MOVE_OK) {
					calibrationErrorDeath("Calibration ERROR, peak-centering move rejected: " + String(result));
				}
				axisState.hallPeakReturnStartedAt = millis();
				axisState.calibrationPhase = 6;
			}
		}

		if (axisState.calibrationPhase == 6 && !stepper->isRunning()) {
			int32_t positionError = stepper->getCurrentPosition() - axisState.hallPeakPosition;
			if (positionError < 0) positionError = -positionError;
			if (positionError > 2) {
				if (millis() - axisState.hallPeakReturnStartedAt > 1000) {
					calibrationErrorDeath("Calibration ERROR, peak-centering did not reach target: " + String(positionError));
				}
				return;
			}
			int val = ReadHallSensor();
			if (val < 130) {
				calibrationErrorDeath("Calibration ERROR, Hall not stable at peak: " + String(val));
			}
			stepper->forceStopAndNewPosition(ZeroOffset);
			MoveToIdle(false);
			axisState.calibrationPhase = -1;
			PrintLog("Calibration successful at Hall peak: " + String(val));
			return;
		}

		//setSpeedSettings();
	}

	void MoveToIdle(bool blocking)
	{
		stepper->setSpeedInHz(1200);
		stepper->setAcceleration(3000);

		if (axisSettings->centerAfterCalibration) {
			stepper->moveTo(((int)axisSettings->totalWorkingRange / (double)2) + ZeroOffset, blocking);
		}
		else {
			stepper->moveTo(ZeroOffset, blocking);
		}
	}

	void setSpeedSettings() {
		stepper->setSpeedInHz(axisSettings->maxSpeed);       // 25000 steps/s
		stepper->setAcceleration(axisSettings->acceleration);    // 80000 steps/s�
	}

public:

	int ReadHallSensor() {
		int val = analogRead(axisSettings->hallSensorPin);
		val += analogRead(axisSettings->hallSensorPin);
		val += analogRead(axisSettings->hallSensorPin);
		val = val / 3;
		return abs(val - 512);
	}

	void begin(FastAccelStepperEngine* engine, AxisSettings* _axisSettings, bool calibrateAtBoot) {
		axisSettings = _axisSettings;
		logHeader = "M" + String(axisSettings->stepperId);
		pinMode(axisSettings->hallSensorPin, INPUT);
		pinMode(axisSettings->enablePin, OUTPUT);
		pinMode(axisSettings->directionPin, OUTPUT);

		// Start motor disabled.
		digitalWrite(axisSettings->enablePin, HIGH);

		stepper = engine->stepperConnectToPin(axisSettings->pulsePin);

		if (stepper) {
			stepper->setDirectionPin(axisSettings->directionPin, axisSettings->reverseDirection);
			stepper->setSpeedInHz(200);
			stepper->setAcceleration(1000);
		}

		if (calibrateAtBoot) {
			EnableMotor();
		}
	}

	void setPosition16Bits(int value) {
		int32_t newPosition = axisSettings->convertPosition16Bits(value);

		if (EnableMotor()) {
			unsigned long time = millis();

			if (axisState.firstActivity == 0) {
				axisState.firstActivity = time;
				axisState.finalVelocityApplied = false;
			}

			if (time - axisState.firstActivity < 250) {
				stepper->setSpeedInHz(max(100, (int)((double)(axisSettings->maxSpeed) * constrain((double)(time - axisState.firstActivity) / ((double)(250)), (double)0, (double)1))));
				stepper->setAcceleration(max(100, (int)((double)(axisSettings->acceleration) * constrain((double)(time - axisState.firstActivity) / ((double)(250)), (double)0, (double)1))));
				stepper->applySpeedAcceleration();
				axisState.finalVelocityApplied = false;
			}
			else if (!axisState.finalVelocityApplied) {
				stepper->setSpeedInHz(axisSettings->maxSpeed);
				stepper->setAcceleration(axisSettings->acceleration);
				stepper->applySpeedAcceleration();
				axisState.finalVelocityApplied = true;
			}

			axisState.lastChange = time;

			if (newPosition != axisState.targetPosition) {
				axisState.targetPosition = newPosition;
				stepper->moveTo(newPosition + ZeroOffset);
			}
		}
	}

	void setMaxSpeed16Bits(uint16_t value) {
		axisSettings->maxSpeed = constrain((uint32_t)value, (uint32_t)100, (uint32_t)24000);
		PrintLog("Speed set to " + String(axisSettings->maxSpeed));
		axisState.finalVelocityApplied = false;
	}

	void setMaxAcceleration32Bits(uint32_t value) {
		axisSettings->acceleration = constrain((uint32_t)value, (uint32_t)100, (uint32_t)80000);
		PrintLog("Acceleration set to " + String(axisSettings->acceleration));
		axisState.finalVelocityApplied = false;
	}

	void update() {
		// automatic motor disable after inactivity unless a calibration is in still in progress
		if (!UpdateCalibration()) {
			if (millis() - axisState.lastChange > idleDelay) {
				if (axisState.firstActivity != 0) {
					axisState.firstActivity = 0;
					MoveToIdle(false);
				}
				if (!stepper->isRunning()) {
					DisableMotor();
				}
			}
		}
		else {
			axisState.lastChange = millis();
		}
	}

	void parkNow() {
		axisState.lastChange = 0;
	}

	void discardCalibration() {
		axisState.motorReady = false;
		axisState.calibrationPhase = 0;
		axisState.lastChange = millis();
	}
};
