#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="${SCRIPT_DIR}/../src"
IDF_ROOT="${IDF_PATH:-$HOME/.espressif/v5.5.2/esp-idf}"
APP_NAME="example"

if [[ ! -f "${IDF_ROOT}/export.sh" ]]; then
	echo "ESP-IDF export script not found at ${IDF_ROOT}/export.sh" >&2
	exit 1
fi

cp "${SRC_DIR}/sdkconfig.defaults" "${SCRIPT_DIR}/sdkconfig.defaults"
cp "${SRC_DIR}/partitions.csv" "${SCRIPT_DIR}/partitions.csv"

cd "${SCRIPT_DIR}"

source "${IDF_ROOT}/export.sh" > /dev/null 2>&1
export PATH="${HOME}/bin:${PATH}"

if [[ ! -f "${SCRIPT_DIR}/sdkconfig" ]] || ! grep -q '^CONFIG_IDF_TARGET="esp32s3"$' "${SCRIPT_DIR}/sdkconfig"; then
	idf.py set-target esp32s3 > /dev/null
fi

idf.py build

cp "${SCRIPT_DIR}/build/${APP_NAME}.bin" "${SCRIPT_DIR}/${APP_NAME}.bin"

echo "Built ${APP_NAME}.bin and copied it to ${SCRIPT_DIR}/${APP_NAME}.bin"