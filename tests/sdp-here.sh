#!/bin/bash
# Same interface as the container wrapper (<dir> '<cmd>'), for a shell where the QNX SDP 8.0
# environment is already sourced (qcc, mkifs, secpolcompile on PATH).
# SPDX-License-Identifier: Apache-2.0
cd "${1:?dir}" && shift && exec bash -c "$*"
