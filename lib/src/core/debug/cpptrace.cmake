# Copyright (c) 2026 Ian Pike.
# SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
#
# Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
# not use this file except in compliance with the License. You may obtain a copy
# of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
# file at the root of the repository or package that contains this file.
#
# Unless a Commercial License covers it, copying, modifying, distributing,
# deploying, installing, or running this file, or Training an AI System on it,
# with notice of the License accepts the License as its Section 8 provides. The
# License allows noncommercial use only, requires everything built from this
# file, including trained models and their weights, to be shared under the
# License with its source, and forbids Military Use and License Washing. Text
# and data mining of this file is reserved under Section 11.5 of the License.
#
# This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
# for the terms governing it.
#
# Commercial licensing: ianpike98cs@gmail.com.

# The one cpptrace pin. The engine and the core package both read it.
set(AZOTH_CPPTRACE_REPOSITORY https://github.com/WizWorksInc/cpptrace.git)
set(AZOTH_CPPTRACE_TAG 9d480f6ed9f4b05071e68e41167c0b564290b749)
# The libdwarf and zstd pins of that cpptrace commit. The engine declares them before cpptrace does.
set(AZOTH_LIBDWARF_REPOSITORY https://github.com/jeremy-rifkin/libdwarf-lite.git)
set(AZOTH_LIBDWARF_TAG 5dfb2cd2aacf2bf473e5bfea79e41289f88b3a5f)
set(AZOTH_ZSTD_URL https://github.com/facebook/zstd/releases/download/v1.5.7/zstd-1.5.7.tar.gz)
