# ALGORITHM RESEARCH
Discussions about my approaches to getting reliable EMG readings from my circuit. This was tested qualitatively using an LED which would trigger at the "high" state for each method - when I flexed my bicep. Note that my `*.mmd` diagrams were made using Claude.

## Thresholding the Samples
At first, I tried to apply a simple cutoff threshold to my amplified EMG signal circuit. Since I had a rough estimate of what voltage reading would result in a "high" signal on my oscilloscope, I tried to get a threshold for both low and high toggle ranges, with a buffer zone in between.

An example graph :
```mermaid
%%{init: {"xyChart": {"xAxis": {"showLabel": false, "showTick": false}, "yAxis": {"showLabel": false, "showTick": false}}}}%%
xychart-beta
    title "EMG signal with upper (ON) and lower (OFF) thresholds"
    x-axis "Time: rest → flex → rest"
    y-axis "Muscle activity (low → high)"
    line [300, 150, 420, 250, 380, 200, 450, 180, 350, 270, 1200, 3100, 1900, 4200, 2400, 3800, 1700, 4500, 2900, 3600, 2200, 4100, 2600, 3300, 1500, 800, 400, 300, 450, 200, 380, 250, 420, 160, 330, 280, 400, 220, 360, 240]
    line [2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600, 2600]
    line [1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800]
```
- **Spiky line:** EMG signal
- **Upper flat line:** ON threshold. The LED turns on when the signal rises above it
- **Lower flat line:** OFF threshold. The LED turns off only when the signal falls below it

As you can see from the sample graph, I ran into problems that a simple gate approach offers:
- My LED would flicker
- I had hard-coded gates for high and low state, which didn't have a baseline of comparison
- The LED would get stuck in the wrong state, purely out of incidental drift or environmental factors

These problems made me seek other approaches.

# Envelope Analysis
To avoid the spiky behaviour causing flickers, I was introduced to the idea of **Envelopes** in signals. In summary, an envelope basically encompasses a varying signal over a period. Think of it as a blanket of snow over a field of grass - the individual blades are rough and scattered, but the snow itself is smooth and layered. It follows the general slope of the terrain instead of spiking at each individual height difference. 

In processing the EMG signals, leveraging trends of the signal, like the envelope, could be a better indicator of when a muscle is generally tense versus generally relaxed, instead of sampling each individual crest and valley as states themselves. 

An example graph :
```mermaid
%%{init: {"xyChart": {"xAxis": {"showLabel": false, "showTick": false}, "yAxis": {"showLabel": false, "showTick": false}}}}%%
xychart-beta
    title "Envelope: the outline of a wave's size"
    x-axis "Time: rest → flex → rest"
    y-axis "Signal"
    line [1, -0.7, 0.9, -0.6, 0.95, -0.8, 1, -0.7, 0.9, -0.6, 1.9, -3.2, 6, -5.6, 9, -6, 9.5, -8, 10, -7, 9, -6, 9.5, -8, 10, -5.6, 5.4, -2.4, 1.9, -0.8, 1, -0.7, 0.9, -0.6, 0.95, -0.8, 1, -0.7, 0.9, -0.6]
    line [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 4, 6, 8, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 8, 6, 4, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1]
    line [-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -2, -4, -6, -8, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10, -10, -8, -6, -4, -2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1]
```
- **Zigzag line:** the EMG wave
- **Top and bottom smooth lines:** the envelope, which traces how big the wave is

To simulate the "following of the wave" idea generally, a suggested approach is to use an **exponentially moving average** for every sampled point, comparing to the EMG baseline.

### Envelope Analysis: Exponential Moving Average
In short, I found success by tuning the upper and lower gates/thresholds for the following process:

```mermaid
flowchart LR
    A[New EMG sample] --> B[Subtract baseline]
    B --> C[Absolute value]
    C --> D[Find gap between sample and current average]
    D --> E[Move average a small step toward sample]
    E --> F[Envelope]
    F -->|next sample| D
```
(Claude advice)

- For a period of time at the beginning, collect samples every millisecond and then get an average of all the samples. This establishes a **baseline** for your EMG signal - the middle of the signal
- **Rectify** every data point by taking its absolute value, meaning all values are positive and the magnitude of every measurement is considered
- For every sample, **subract the baseline** calculated earlier to get relative measurements
- Get an average envelope estimation, by adding the difference of your current raw signal sample and the previous envelope estimation, multiplied by a small `ALPHA` value, representing the influence of each data point on the average: 
	```cpp
	int32_t relative = abs(result->raw - baseline);
 	raw_envelope += ALPHA * (relative - raw_envelope);
	```
	- The smaller `ALPHA` gets, the more blanket-of-snow-like the envelope estimation behaves
	- This is essentially a software low-pass filter, which smooths out small hiccups in the sample signal with a small `ALPHA` decreasing the contribution of each change when compared to the average
	- As the muscle is tensed or relaxed, the `raw_envelope` catches up to the change in the average amplitude, thanks to the moving average calculation. This is what is used as the comparison for each "high" and "low" signal fence

Graphically, here is a comparison of this method to the EMG data :
```mermaid
%%{init: {"xyChart": {"xAxis": {"showLabel": false, "showTick": false}, "yAxis": {"showLabel": false, "showTick": false}}}}%%
xychart-beta
    title "Moving average with a small alpha: smoother but slower"
    x-axis "Time: rest → flex → rest"
    y-axis "Size of signal"
    line [300, 150, 420, 250, 380, 200, 450, 180, 350, 270, 1200, 3100, 1900, 4200, 2400, 3800, 1700, 4500, 2900, 3600, 2200, 4100, 2600, 3300, 1500, 800, 400, 300, 450, 200, 380, 250, 420, 160, 330, 280, 400, 220, 360, 240]
    line [300, 285, 299, 294, 302, 292, 308, 295, 301, 298, 388, 659, 783, 1125, 1252, 1507, 1526, 1824, 1931, 2098, 2109, 2308, 2337, 2433, 2340, 2186, 2007, 1837, 1698, 1548, 1431, 1313, 1224, 1118, 1039, 963, 907, 838, 790, 735]
    line [2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200]
    line [1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800]
```
- **Spiky line:** rectified EMG samples (absolute value)
- **Smoother line:** moving average with a small alpha. Very smooth, but it rises slowly during the flex and is still coming down well after the muscle relaxes
- **Flat Lines:** upper and lower gates for "high" and "low" EMG signal recognition
### Envelope Analysis: RMS Method
Very similar to using exponential moving averages for getting a general signal envelope, **root mean squared** values for the change in average EMG wave samples work in the same ways.
```mermaid
flowchart LR
    A[New EMG sample] --> B[Subtract baseline]
    B --> C[Square the value]
    C --> D[Find gap between squared sample and current squared average]
    D --> E[Move squared average a small step toward squared sample]
    E --> F[Take the root = Envelope]
    E -->|next sample| D
```
- For a period of time at the beginning, collect samples every millisecond and then get an average of all the samples. This establishes a **baseline** for your EMG signal - the middle of the signal
- **Square** each data sample, meaning all values are positive and the magnitude of each is considered is considered proportionally as this is a parabolic relationship
- For every sample, **subract the baseline** calculated earlier to get relative measurements
- Get a RMS calculation to nudge the average sample mean squared, by adding the difference between the current sample squared, and the sample mean squared. Multiply this by a small `ALPHA` value, representing the influence of each data point on the average:
	```cpp
	float sample = (float)(result->raw - baseline);
    envelope_mean_squared += ALPHA * ((sample * sample) - envelope_mean_squared);    
    float rms_envelope = sqrtf(envelope_mean_squared);
	```
	- The smaller `ALPHA` gets, the more blanket-of-snow-like the envelope estimation behaves
	- This is essentially a software low-pass filter, which smooths out small hiccups in the sample signal with a small `ALPHA` decreasing the contribution of each change when compared to the average
	- As the muscle is tensed or relaxed, the `rms_envelope` catches sudden increases in MUAPs faster, given the parabolic relationship with squared samples and their contribution to the average. 

Below is another graph, this time showing the difference in the RMS enveloping vs. exponential moving averages:
```mermaid
%%{init: {"xyChart": {"xAxis": {"showLabel": false, "showTick": false}, "yAxis": {"showLabel": false, "showTick": false}}}}%%
xychart-beta
    title "Moving average vs RMS with a small alpha"
    x-axis "Time: rest → flex → rest"
    y-axis "Size of signal"
    line [300, 150, 420, 250, 380, 200, 450, 180, 350, 270, 1200, 3100, 1900, 4200, 2400, 3800, 1700, 4500, 2900, 3600, 2200, 4100, 2600, 3300, 1500, 800, 400, 300, 450, 200, 380, 250, 420, 160, 330, 280, 400, 220, 360, 240]
    line [300, 285, 299, 294, 302, 292, 308, 295, 301, 298, 388, 659, 783, 1125, 1252, 1507, 1526, 1824, 1931, 2098, 2109, 2308, 2337, 2433, 2340, 2186, 2007, 1837, 1698, 1548, 1431, 1313, 1224, 1118, 1039, 963, 907, 838, 790, 735]
    line [300, 289, 304, 299, 308, 299, 318, 307, 311, 307, 479, 1080, 1188, 1742, 1818, 2102, 2066, 2422, 2474, 2608, 2571, 2762, 2746, 2806, 2704, 2578, 2449, 2325, 2210, 2098, 1994, 1893, 1801, 1709, 1625, 1544, 1470, 1397, 1330, 1264]
    line [2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200, 2200]
    line [1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800, 1800]
```
- Spiky line: rectified EMG samples (absolute value)
- Lower smooth line: moving average with a small alpha. Very smooth, but it rises slowly during the flex and is still coming down well after the muscle relaxes
- Upper smooth line: RMS envelope with the same alpha. Squaring makes big spikes count more, so it rises sooner and higher, and stays above the moving average as it decays
- Flat lines: upper and lower gates for "high" and "low" EMG signal recognition