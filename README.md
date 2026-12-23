# Basic_S — Integrated Statistical Research Platform

<img width="550" height="276" alt="LOGO設計初稿2" src="https://github.com/user-attachments/assets/75ef7a2f-e8b0-4f05-97f6-dbdbc4843726" />

[繁體中文](README.zh-TW.md) · [Quick start](docs/getting-started/README.md) · [Windows build](BUILDING.md) · [Methods](docs/scientific/README.md) · [Changes](CHANGELOG.md)

Basic_S is a statistical research platform that integrates data processing, statistical analysis, mathematical modeling, scientific visualization, and reproducible research workflows across multiple disciplines.

**Windows x64 · In development · [GPLv3](LICENSE.txt)**

Start with a question you can check by hand. In the [six-row example](docs/getting-started/README.md), three of five valid measurements are at most four. The empirical CDF should read **0.6**. Change one value and compare the saved analysis with the new result.

## Current Capabilities

| Workspace | What you can do |
| --- | --- |
| Data | Import CSV or TSV, inspect missing values and manage multiple datasets. |
| Statistics | Explore distributions, compare groups, fit regression models and examine survival or multivariate data. Check the [47 method entries](docs/statistics/README.md) for input requirements. |
| Visualization | Map columns to 2D charts and adjust styles and animation. |
| Workflow | Connect data processing steps. |
| Dashboard | Compare charts side by side and check their scales. |
| Mind Map | Organize questions, assumptions and notes. |

### Which measurements vary together?

Use [48 synthetic weekly observations](docs/user/images/showcase/Study.csv). In principal component analysis (PCA), select Systolic, Diastolic and Pulse. Keep Week as an identifier. With the covariance matrix, the first two components explain about **95.31%** of total variance. Changing the units can change this result.

![RC47b PCA biplot with weekly scores and variable loadings](docs/user/images/showcase/statistics.png)

Read points as weekly scores and lines as variable loadings on separate scales. Compare the [results table](docs/user/images/showcase/results.png) with the [Dashboard](docs/user/images/showcase/dashboard.png), where the two pressure axes have different ranges. The [Mind Map](docs/user/images/showcase/mindmap.png) illustrates study planning. See the [capture notes](docs/user/images/showcase/README.md).

## Experimental Features

Explore formula previews in Math Pad. Treat interactive chart queries as method-specific. For example, empirical CDF queries use steps within the sample range. Check the [method matrix](docs/research/H_FINAL_METHOD_MATRIX.md) before relying on a view. Some views still need verification.

## Known Limitations

There is no stable binary advertised here. The standalone app is the focus. The original AviUtl2 plug-ins are unmaintained. Long sessions, bilingual layouts and clean-machine deployment still need review. Historical tests cover specific builds. See the [release checklist](docs/development/RELEASE_CHECKLIST.md).

Basic_S is intended for research. It has no claim of clinical validation or regulatory approval. The examples provide no diagnostic guidance. Full molecular dynamics, CFD and FEM solvers are outside the current scope.

## Future Roadmap

Statistics is the core, mathematics provides the theoretical foundation, and data connects the research disciplines. Reproducibility and rigor guide how we integrate external scientific tools to complement that core. See the [roadmap](docs/development/ROADMAP.md).

*From Mathematics to Life.*

## Participate

See the [architecture](docs/developer/README.md), [contribution guide](CONTRIBUTING.md), [security policy](SECURITY.md), [citation metadata](CITATION.cff) and [third-party notices](THIRD_PARTY_NOTICES.md). The software comes without warranty under the terms of the license.
