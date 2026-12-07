# Joystick module evaluation

The objective is not simply to find the highest nominal ADC resolution. The complete human interface matters: mechanical feel, repeatability, electrical stability and usable range.

## Candidate classes

- Conventional potentiometer joystick modules.
- TMR replacement modules for Xbox controllers.
- TMR replacement modules for PlayStation controllers.
- Hall-effect modules.
- Other repair/replacement or DIY mechanisms.

Do not assume that modules marketed for different controller generations have compatible pinouts, supply requirements or transfer functions.

## Electrical tests

- Supply current and voltage.
- Output voltage range on both axes.
- Centre voltage and centre drift.
- Noise at rest.
- Repeatability after returning to centre.
- Monotonicity and linearity.
- Hysteresis between outward and return sweeps.
- Cross-axis coupling.
- Effective resolution after noise and filtering.
- Behaviour at the mechanical limits.

## Mechanical / human-interface tests

- Force required to leave centre.
- Force/displacement curve across travel.
- Return-to-centre feel and consistency.
- Stick height, cap shape and grip.
- Range of motion and mechanical stops.
- Perceived smoothness, friction, looseness and fatigue.
- Suitability for the intended robot-control task.

## Suggested comparison method

Use the same fixture, supply, ADC backend, sampling rate and calibration procedure for each candidate. Repeat tests across several units where possible. Keep raw data so later filtering or calibration changes can be evaluated without repeating every physical test.
