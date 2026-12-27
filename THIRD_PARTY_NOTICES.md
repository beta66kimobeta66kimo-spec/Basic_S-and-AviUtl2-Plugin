# Third-party notices · 第三方聲明

Original Basic_S code is distributed under [GPLv3](LICENSE.txt). Retain copyright and license notices. Provide matching source and build instructions with any binary distribution. No binary, host application, encoder, third-party fonts or external research models are bundled here.

## Platform and optional tools

Python, NumPy and R are separate validation tools. Consult the [historical library register](docs/research/OPEN_SOURCE_REGISTER.md), [patent review](docs/research/PATENT_REVIEW_REGISTER.md) and [data credits](docs/research/DATASET_REGISTER.md). Historical binaries require separate source and license checks.

Windows SDK components including Microsoft DirectXMath are used for the native build. See the [upstream license](https://github.com/microsoft/DirectXMath/blob/main/LICENSE). The three historical AviUtl ExEdit2 headers are included under the MIT notice below. Windows system fonts are referenced at runtime. UI Moments informed interaction design only. No gallery assets are licensed by this notice.

Video export may invoke a separate [FFmpeg](https://ffmpeg.org/legal.html) installation. Check the specific encoder build, license options and applicable codec rights before redistribution. Reference material, data and images retain their own rights. The five project illustrations are supplied for documentation display. No general asset license is implied.

本候選僅含原始碼、測試及文件。外部編碼器、系統字型、研究模型與外掛宿主均未隨附。展示圖授權限已確認的專案展示範圍。

## Historical data attribution · 歷史資料來源


衛生福利部中央健康保險署 [2026] [近5年特約醫院執業登記及報備支援護理人員人數](https://data.gov.tw/dataset/174661)（174661，民國115年10月桃園市快照）。此開放資料依政府資料開放授權條款 (Open Government Data License) 進行公眾釋出，使用者於遵守本條款各項規定之前提下，得利用之。[政府資料開放授權條款第1版](https://data.gov.tw/license)。

No government data files are included. Historical processing used an [intermediary](https://data.suhwanjan.com/). Attribution does not establish permission for every derivative.

## Preserved SDK and DirectXMath notices

The following notices accompany the legacy plug-in sources. The headers include/filter2.h, include/plugin2.h and include/module2.h match the [author’s SDK](https://spring-fragrance.mints.ne.jp/aviutl/) archive dated 2026-06-28 after accounting for line endings, an added cstdint include in filter2.h and comment encoding changes in module2.h. The date identifies the archive used for comparison. It is not an upstream release number. Preserve these notices with copies or substantial portions of the respective software. The host application is separate.

以下保留舊外掛所用 SDK 的授權及 SDK 隨附的 DirectXMath 聲明。日期為比對用封存版日期，未涵蓋宿主程式，也未將第三方檔案改授 GPLv3。

~~~text
---------------------------------
AviUtl ExEdit2 Plugin SDK License
---------------------------------

The MIT License

Copyright (c) 2025 Kenkun

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
~~~

~~~text
- DirectXMathのライセンス -

        MIT License

        Copyright (c) Microsoft Corporation.

        Permission is hereby granted, free of charge, to any person obtaining a copy
        of this software and associated documentation files (the "Software"), to deal
        in the Software without restriction, including without limitation the rights
        to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
        copies of the Software, and to permit persons to whom the Software is
        furnished to do so, subject to the following conditions:

        The above copyright notice and this permission notice shall be included in all
        copies or substantial portions of the Software.

        THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
        IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
        FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
        AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
        LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
        OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
        SOFTWARE
~~~
