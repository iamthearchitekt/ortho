# ORTHO Beta • Profile guide

Use the menu at the top of the right panel. Choosing a look resets the sliders to that look's defaults. Undo restores the previous settings. Export preserves the full oriented frame.

## Werwulf / Cinematic ortho

This independent interpretation combines reduced red sensitivity in linear light, darker middle tones, fine local contrast, fixed monochrome grain and restrained colour. A sample of the original estimates brightness and the prevalence of amber light. Cool and dim frames receive a quieter treatment. Warm scenes retain more amber in lit areas. A photograph dominated by warm objects can also trigger this response. Exposure adjusts the print brightness. Desaturation at 100% removes the residual colour at neutral Tint.

Eggers describes making a monochrome duplicate and reintroducing colour in [The Credits](https://www.motionpictures.org/2026/12/werwulf-director-robert-eggers-on-sinking-his-fangs-into-his-latest/). The exact grade, original negatives and matching ungraded frames were unavailable. This profile uses an original curve and estimated grain. It does not reproduce a measured Double-X response.

### Reference measurements

Three public JPEGs credited to Focus Features. The first two appear in [the December stills gallery](https://nothingbutgeek.com/2026/12/werwulf-hits-theaters-in-2-weeks/) and the third accompanies the interview above. Press crops and compression can differ from the theatrical print. No stills are embedded.

| Image | Scene | Median luma | 95th percentile luma | Median RGB spread | 95th percentile spread |
| --- | --- | ---: | ---: | ---: | ---: |
| WW_TP01_01435 | Window | 16 | 70 | 2 | 5 |
| 015_FFB_0050_v1040 | Woodland | 49 | 107 | 9 | 16 |
| WW_TP01_00997_R | Warm interior | 18 | 98 | 10 | 69 |

Luma is 0.2126 R + 0.7152 G + 0.0722 B on encoded 8-bit JPEG values. Spread is the brightest channel minus the darkest per pixel. These measurements guided the palette and tonal curve. Input lighting and subject matter still determine the final histogram.

## Photographic RGB approximations

- **Orthochromatic** gives blues and greens more weight while darkening reds.
- **Actinic / Collodion** favours blue strongly and steepens midtone contrast.
- **Infrared-inspired** lifts visible greens and darkens blue skies. It cannot sense infrared or distinguish all foliage from painted surfaces.
- **Panchromatic** balances all three channels with mild print contrast.
- **Spectral** suppresses warm tones and retains blue and cyan colour.

The four ILFORD settings remain separate. See CALIBRATION.md for the model assumptions. Neutral monochrome and Color baseline remain available.

## Windows build

Run Source/build.cmd with Visual Studio 2026 Community and the desktop C++ tools installed, or from an x64 Visual Studio developer prompt. It builds the standalone application and runs the processing and integration tests. The checked-in profile.h is sufficient. Regenerating it via fit.py requires NumPy and SciPy.
