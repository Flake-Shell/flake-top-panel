#!/usr/bin/env bash
# SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
# SPDX-License-Identifier: GPL-3.0-only
#
# From illogical-impulse (end-4/dots-hyprland @ cbd6bd02), unmodified
# apart from this header.
# See NOTICE.md in the shell directory.


# Get the list, skip the header, and extract the first column (model names)
model_names=$(ollama list | tail -n +2 | awk '{print $1}')

# Build a JSON array
json_array="["
for name in $model_names; do
    json_array+="\"$name\","
done

# Remove trailing comma and close the array
json_array="${json_array%,}]"

# Output the JSON array
echo "$json_array"
