// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Part of HuskyPanel's Flake.Runtime: an independent implementation of the
// QML API the shell expects. It contains no Quickshell code.

pragma Singleton
import QtQuick
import Flake.Backend

// BlueZ state from the backend, shaped like the shell expects.
QtObject {
    id: root

    function wrapDevice(entry) {
        return Object.assign({}, entry, {
            connecting: entry.state === "connecting",
            connect: () => BluetoothHandler.connectDevice(entry.address),
            disconnect: () => BluetoothHandler.disconnectDevice(entry.address),
            pair: () => BluetoothHandler.pairDevice(entry.address),
            forget: () => BluetoothHandler.forgetDevice(entry.address),
            setTrusted: trusted => BluetoothHandler.setTrusted(entry.address, trusted),
        });
    }

    readonly property var deviceList: BluetoothHandler.allDevices.map(d => root.wrapDevice(d))
    readonly property var devices: ({ values: root.deviceList })
    readonly property var adapters: ({ values: BluetoothHandler.adapters })
    readonly property QtObject defaultAdapter: BluetoothHandler.adapters.length > 0 ? root.adapter : null

    readonly property QtObject adapter: QtObject {
        id: adapter
        property bool enabled: BluetoothHandler.bluetoothEnabled
        property bool discovering: BluetoothHandler.discovering
        readonly property var devices: root.devices

        onEnabledChanged: {
            if (enabled !== BluetoothHandler.bluetoothEnabled)
                BluetoothHandler.setEnabled(enabled);
        }
        onDiscoveringChanged: {
            if (discovering !== BluetoothHandler.discovering)
                BluetoothHandler.setDiscovering(discovering);
        }
    }

    // Writes above replace the bindings; keep following the backend.
    readonly property bool backendEnabled: BluetoothHandler.bluetoothEnabled
    readonly property bool backendDiscovering: BluetoothHandler.discovering
    onBackendEnabledChanged: adapter.enabled = backendEnabled
    onBackendDiscoveringChanged: adapter.discovering = backendDiscovering
}
