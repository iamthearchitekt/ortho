# ORTHO Beta model notes

This independent approximation uses the [ILFORD ORTHO PLUS technical sheet](https://www.ilfordphoto.com/amfile/file/download/file/1948/product/1658), October 2019, pp. 1â€“3. It is not endorsed by ILFORD.

## Film response

I sampled the p. 1 wedge spectrogram at 5 nm intervals, interpreted the vertical axis as relative linear sensitivity, and used zero above the plotted cutoff near 565 nm. The diagram is marked 2850 K. Its exact calibration, normalization and lamp compensation are unknown. Wavelengths below 380 nm are excluded because ordinary RGB captures cannot reliably resolve UV. The fit uses 380â€“730 nm. Published artwork limits the precision of all digitized samples.

Source/fit.py reproduces the constrained fit and prints synthetic validation metrics. Inputs are sRGB-like, white-balanced photographs. The two lighting assumptions are daylight D65 and a 2850 K Planckian source. CIE 1931 2-degree color matching functions and D65 use 10 nm samples interpolated to 5 nm. The tungsten RGB model uses Bradford white adaptation. Each reference exposure integrates illumination times smooth synthetic reflectance times the digitized sensitivity, relative to diffuse white. Out-of-gamut samples are excluded. The solver minimizes squared fractional exposure residuals with a 0.03 denominator floor term, nonnegative RGB coefficients and unit sum. ISO 80 daylight and 40 tungsten identify exposure conditions. The software assumes compensated images and does not add a second exposure correction.

| Illuminant | Linear R | Linear G | Linear B | Held-out in-gamut samples | Median absolute EV error | 95th percentile |
|---|---:|---:|---:|---:|---:|---:|
| D65 | .01224 | .36957 | .61819 | 5714 | .032 | .229 |
| 2850 K | .00000 | .57850 | .42150 | 5275 | .028 | .203 |

These are deviations from the mathematical model before tone mapping. They cannot establish agreement with photographed film. Distinct spectra may produce the same RGB triplet. Camera white balance, existing contrast, lighting, color processing and clipping all affect results.

## Development and viewing

The two negative density curves use p. 3 ID-11 stock, intermittent agitation, 20 Â°C, 8 and 10 minutes (average gradients 0.62 and 0.70). Readings are approximated every 0.125 log exposure units with interpolation in obscured areas. Relative log exposure 2.55 is assigned to 18% gray. Paper rendering uses a modeled positive print response with a density exponent of 1.41, neutral gray anchoring and smooth highlight compression. The exposure placement and positive print are design assumptions. The manufacturer's chart describes negative density, not a finished positive image.

## Grain

ILFORD describes this as fine grain. The cited sheet gives no quantitative grain power spectrum or density-dependent granularity. The grain is a fixed synthetic estimate. It is not measured from ORTHO PLUS scans. The 6 micrometre spacing of the random field is a model correlation scale, not a silver crystal diameter. A 6000 by 4000 field spans 36 by 24 mm with a centered crop to the source aspect ratio. The software integrates a continuous tent-filtered field over each source pixel. An estimated 0.050 density term at the lattice nodes is modulated by negative density and local print slope. The same realization is used in preview and export, with the same physical scale at different input resolutions. The grain map is cached once per image. No arbitrary per-pixel size, amount or roughness controls remain.

The tests check area averaging at multiple resolutions, tone monotonicity, channel response, alpha, repeatability and preview/export consistency. A physical calibration would require matched controlled exposures, a step wedge, uniform-density frames and scans of known magnification for both development conditions.

## References

- [ILFORD ORTHO PLUS 35mm](https://www.ilfordphoto.com/ortho-plus-35mm)
- [CIE standard illuminant D65](https://doi.org/10.25039/CIE.DS.hjfjmt59)
- [CIE 1931 colour-matching functions, 2 degree observer](https://doi.org/10.25039/CIE.DS.xvudnb9b)
