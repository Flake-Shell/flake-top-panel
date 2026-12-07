// SPDX-FileCopyrightText: end-4 and the dots-hyprland contributors <https://github.com/end-4/dots-hyprland>
// SPDX-FileCopyrightText: 2026 CharOfString <root@charofstring.cc>
// SPDX-License-Identifier: GPL-3.0-only
//
// Chooses the media player the bar shows. The duplicate-player filter
// (isRealPlayer) is from illogical-impulse (end-4/dots-hyprland @ cbd6bd02);
// the rest was written for HuskyPanel in December 2026.
// See NOTICE.md in the shell directory.

pragma Singleton
pragma ComponentBehavior: Bound

import QtQuick
import Flake.Runtime

import flake.common

/**
 * The active MPRIS player: the one the user picked or that most recently
 * started playing, else any player that is playing, else the first one.
 */
Singleton {
    id: root

    // Players worth showing, without the duplicates some setups expose.
    readonly property var players: Mpris.players.values.filter(player => root.isRealPlayer(player))

    // Set when a player starts playing or by setActivePlayer().
    property MprisPlayer preferredPlayer: null

    readonly property MprisPlayer activePlayer: {
        const list = root.players;
        if (root.preferredPlayer && list.indexOf(root.preferredPlayer) >= 0)
            return root.preferredPlayer;
        return list.find(player => player.isPlaying) ?? list[0] ?? null;
    }

    readonly property bool isPlaying: root.activePlayer?.isPlaying ?? false

    readonly property bool hasActivePlasmaIntegration: Mpris.players.values.some(
        p => p.dbusName?.startsWith('org.mpris.MediaPlayer2.plasma-browser-integration')
    )
    function isRealPlayer(player) {
        if (!Config.options.media.filterDuplicatePlayers) {
            return true;
        }
        return (
            // Remove native browser buses only if plasma-browser-integration is actually active on D-Bus
            !(hasActivePlasmaIntegration && player.dbusName.startsWith('org.mpris.MediaPlayer2.firefox')) && !(hasActivePlasmaIntegration && player.dbusName.startsWith('org.mpris.MediaPlayer2.chromium')) &&
            // playerctld just copies other buses and we don't need duplicates
            !player.dbusName?.startsWith('org.mpris.MediaPlayer2.playerctld') &&
            // Non-instance mpd bus
            !(player.dbusName?.endsWith('.mpd') && !player.dbusName.endsWith('MediaPlayer2.mpd')));
    }

    function setActivePlayer(player: MprisPlayer) {
        root.preferredPlayer = player;
    }

    function togglePlaying() {
        if (root.activePlayer?.canTogglePlaying)
            root.activePlayer.togglePlaying();
    }

    function previous() {
        if (root.activePlayer?.canGoPrevious)
            root.activePlayer.previous();
    }

    function next() {
        if (root.activePlayer?.canGoNext)
            root.activePlayer.next();
    }

    function pauseAll() {
        for (const player of Mpris.players.values) {
            if (player.isPlaying && player.canPause)
                player.pause();
        }
    }

    // Whichever player starts playing becomes preferred. Comparing the set of
    // playing players with the previous one ignores re-evaluations in which
    // nothing started.
    readonly property var playingPlayers: root.players.filter(player => player.isPlaying)
    property var previouslyPlaying: []
    onPlayingPlayersChanged: {
        const started = root.playingPlayers.filter(p => root.previouslyPlaying.indexOf(p) < 0);
        if (started.length > 0)
            root.preferredPlayer = started[started.length - 1];
        root.previouslyPlaying = root.playingPlayers;
    }

    IpcHandler {
        target: "mpris"

        function pauseAll(): void { root.pauseAll(); }
        function playPause(): void { root.togglePlaying(); }
        function previous(): void { root.previous(); }
        function next(): void { root.next(); }
    }
}
