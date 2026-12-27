# Basic_S — Integrated Statistical Research Platform

*From Mathematics to Life.*

[繁體中文](README.zh-TW.md) · [Quick start](docs/getting-started/README.md) · [Windows build](BUILDING.md) · [Methods](docs/scientific/README.md) · [Changes](CHANGELOG.md)

Basic_S is a general-purpose statistical research platform integrating data processing, statistical analysis, mathematical modeling, scientific visualization, and reproducible research workflows.

**AI Research Assistant — Currently Unavailable**

ChatGPT integration is currently under development and pending authorization resolution. Core statistical analysis, mathematical modeling, scientific visualization and local research tools remain available offline.

**Windows x64 · In development · [GPLv3](LICENSE.txt)**

Start with a question you can check by hand. In the [six-row example](docs/getting-started/README.md), three of five valid measurements are at most four. The empirical CDF should read **0.6**. Change one value and compare the saved analysis with the new result.

## Current Capabilities

| Workspace | What you can do |
| --- | --- |
| Data | Import CSV or TSV, inspect missing values and manage multiple datasets. |
| Statistics | Explore distributions, compare groups, fit regression models and examine survival or multivariate data. Check the [47 method entries](docs/statistics/README.md) for input requirements. |
| Modeling | Define equations in Math Pad, fit parameters and sample numerical solutions. |
| Visualization | Map columns to 2D charts, explore 3D sections and export supported views. |
| Workflow | Connect data processing steps. |
| Dashboard | Compare charts side by side and check their scales. |
| Mind Map | Organize questions, assumptions and notes. |

### Which measurements vary together?

Use [48 synthetic weekly observations](docs/user/images/showcase/Study.csv). In principal component analysis (PCA), select Systolic, Diastolic and Pulse. Keep Week as an identifier. With the covariance matrix, the first two components explain about **95.31%** of total variance. Changing the units can change this result.

![RC47b PCA biplot with weekly scores and variable loadings](docs/user/images/showcase/statistics.png)

Read points as weekly scores and lines as variable loadings on separate scales. Compare the [results table](docs/user/images/showcase/results.png) with the [Dashboard](docs/user/images/showcase/dashboard.png), where the two pressure axes have different ranges. The [Mind Map](docs/user/images/showcase/mindmap.png) illustrates study planning. See the [capture notes](docs/user/images/showcase/README.md).


The screenshots show the earlier RC47b interface with synthetic data. Inspect the [data lifecycle](docs/user/images/showcase/Basic_S_Data_Lifecycle.png) for the original design.

### How well does a model fit?

Fit an exponential decay to a synthetic time series. Inspect individual residuals before comparing parameter settings. A local minimum does not establish a unique solution. For biostatistics, review censoring before reading a survival curve. For an enzyme example, fit Michaelis–Menten only under a common, uninhibited condition.

### What can I export?

Save a new BSPJ project before changing source data. Export charts to PNG. Selected scientific animations support GIF or MP4 with a separately configured encoder. The [feature matrix](docs/FEATURES.md) separates previews from established workflows.

## Limits and plans

See the [alpha notes](RELEASE_NOTES.md) and [validation guide](docs/scientific/README.md). No binary is distributed with this source candidate. Historical AviUtl2 plug-ins are discontinued. This software is for research and teaching. It has no clinical validation or regulatory approval. Full molecular dynamics, CFD and FEM solvers are outside the current scope.

## Future Roadmap

Statistics is the core, mathematics provides the theoretical foundation, and data connects the research disciplines. Reproducibility and rigor guide how we integrate external scientific tools to complement that core. See the [roadmap](docs/development/ROADMAP.md).



## Participate

See the [architecture](docs/developer/README.md), [contribution guide](CONTRIBUTING.md), [security policy](SECURITY.md), [citation metadata](CITATION.cff) and [third-party notices](THIRD_PARTY_NOTICES.md). The software comes without warranty under the terms of the license.
