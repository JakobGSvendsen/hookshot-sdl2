#!/bin/sh
cd "$(dirname "$0")"
# Set CB_DEBUG=1 to log button/axis numbers to hookshot.log. Right stick is axes 3/4 (L2 and R2 are axes 2 and 5). Override with CB_RSX / CB_RSY.
export CB_DEBUG=1
./hookshot > hookshot.log 2>&1
