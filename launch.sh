#!/bin/sh
cd "$(dirname "$0")"
# Set CB_DEBUG=1 to log button/axis numbers to hookshot.log. Override right-stick axes with CB_RSX / CB_RSY.
export CB_DEBUG=1
./hookshot > hookshot.log 2>&1
