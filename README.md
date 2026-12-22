
### Installation
- Download [latest official release](https://github.com/coastalredwood/Zeal/releases/latest) zip
  (not the repo source code zip, do not click on any green button labeled "Code")
- Unzip into a folder and then copy the folder contents to root game directory
  - The `zeal.asi` file should end up in the root game folder, not a uifiles/ subfolder
- Test Zeal installation in game by typing "/zeal version" and "/help zeal".
- Configure Zeal by assigning new key binds and using the new Zeal options window.
- Optionally install a third party custom ui skin to take advantage of custom gauges and labels

To disable Zeal, just delete the zeal.asi file.

### Description
Zeal adds quality of life functionality to legacy TAKP game clients. It aims to make the experience
more enjoyable and accessible while not fundamentally changing the game's difficulty, but it should
only be used when permitted by authorized servers.

Zeal custom code is entirely open source. The releases are built by github servers directly
from the repo source, providing full transparency on the release contents.


### Features
- Camera motion improvements (major improvements to third person view)
- Additional key binds (tab targeting, corpse cycling, strafe, pet, map,
  autoinventory, autofire, buy/sell stacks, per character)
- Additional commands (melody, autofire, useitem, bandolier, autoinventory, autobank,
  link all, loot all, raid survey, singleclick, show loot lockouts, etc)
- Integrated map (see In-game Map section below)
- Additional ui support (new gauges, bag control & locking, looting, spellsets, targetrings,
  nameplates, right click to equip, skill window sorting, ctrl for context menus/looting,
  tagging (text and shapes), raidbars, target of target, etc)
- Autostand on move/cast, autosit on camp with export inventory/spellbook/PoP flags option,
  enhanced autorun behavior option
- Enhanced chat (% replacements, additional filters and colors, tell windows,
  tab completion, copy and paste, per character autojoin channels)
- Optional enhanced spell info (spells, scrolls, items) on info displays
- Optional mouseover tooltips for items, spells, buffs and songs
- Notification sounds (tells, group invites)
- Third party tool support (silent log messages, direct ZealPipes)
- Various client bug fixes and patches (crash fixes, helm graphical glitches, etc)
- Native 4k support with bigger font support (requires custom upscaled xml files)

#### Description of zip file contents
1. `Zeal_README.md`: A copy of this readme file
2. `Zeal.asi`: Executable code that is loaded when game sound is enabled
3. `Zeal.pdb`: Symbol debug file for the `zeal.asi`. Developer use only.
4. `uifiles/zeal`: Folder with Zeal specific UI modifications (options, new features)
   - The files in `uifiles/zeal` override `uifiles/default` and `uifiles/<your_skin>`

#### Storage location of Zeal settings
1. `zeal.ini`: Contains most of the zeal settings (some common, some per character)
2. `client.ini`: Contains extended key binds
3. `UI_<name>_pq.ini`: Configuration of Zeal client windows (map, extra item display, options)
4. `<name>_spellsets.ini`: Per character saved spell sets
5. `<name>_protected.ini`: Per character saved /protect item list
6. `<name>_bandolier.ini`: Per character saved /bandolier sets
7. `<name>-Triggers.txt`: Manually created source for /triggers
8. `zeal_spell_effects_override.ini`: Optional individual spell effects overrides.

### Chat % Replacements
- %n or %mana for mana%
- %h or %hp for hp%
- %loc for your location
- %th or %targethp for your targets health %

### Commands (`/help zeal`)
___
- `/abbreviatedchat`
  - **Aliases:** `/abc`
  - **Arguments:** none, `0`-`2`
  - **Example:** `/abc` toggles on (1) and off (0)
  - **Example:** `/abc 0` off: normal chat and logging
  - **Example:** `/abc 1` on: abbreviates chat messages
  - **Example:** `/abc 2` abbreviates chat messages and logging
  - **Description:** Slims down most player chat messages.

- `/alarm`
  - **Arguments:** `oldui`
  - **Description:** Re-opens the alarm window, if oldui is specified it allows for an alarm on it.

- `/aspectratio`
  - **Aliases:** `/ar`
  - **Description:** Change your aspect ratio.

- `/assist`
  - **Arguments:** `on`, `off` (Zeal extends these to per character if option set)
  - **Description:** In addition to adding per character support, a second option will generate warnings
    and clear the target if the assist fails (assistee out of range).

- `/assistbar`
  - **Arguments:** `on`, `off`, `toggle`:  Enables or disables the assistbar (target of target, ToT) \
                   `position <left> <top>`: Specifies left top of the target of target name and health bar \
                   `font <size>`: Sets the font size (8,9,10,12,14,16,20,24,28,32) \
                   `mode <assist | defend>`: Shows target of my target (assist) or who hit my target (defend) \
                   `window <ms>`: Sets time window (in milliseconds) of combat damage history used for targeting information \
                   `refresh <on | off> [interval_ms]`: Enables/disables a silent auto-poll using /assist of your target \
                                                       Setting interval_ms == 0 performs a single poll when switching targets
  - **Example:** `/assistbar position 1000 100` Sets (x, y) = (left, top) = (1000, 100).
  - **Example:** `/assistbar refresh on 5000` Enables a silent /assist poll every 5 seconds.
  - **Description:** Shows the "assist candidate" for your current target (name & health bar) at a configurable
          on screen position. This is tracked using a combination of /assist responses (either normal manual or the optional
          silent auto-refresh results), damage inference (assist = target of target = who my target last damaged and
          defend = who last damaged my target), animation inference (mob executes a melee animation at a player), or the
          the proposed Quarm-specific TargetHoTT update packet. The update sources do have rule-based range limits with
          Range:DamageMessages = 75, Range:Anims = 135, and ASSIST_RANGE = 250. The ToT color changes at distances > 135.

- `/autobank`
  - **Aliases:** `/autoba`, `/ab`
  - **Description:** Drops whatever is on your cursor into your bank. [requires you to be at a banker] (not fully functional atm)

- `/autoconsent`
  - **Description:** Toggles the enable of auto-consenting from a /tc sent by a guild, group, or raid member.

- `/autoaaswitch`
  - **Arguments:** `off`, `<threshold_low> <threshold_high>` (low switches to 0% aa and high to 100% aa)
  - **Description:** Sets exp level threshold to auto-switch to 0% or 100% AA.
  - **Example:** `/autoaaswitch 60.5 60.99`: Sets to 0% AA below 60.5 and to 100% AA above 60.99.

- `/autofire`
  - **Aliases:** `/af`
  - **Arguments:** none (toggles), `on`, `off`
  - **Description:** Enables/disables ranged autofire mode.

- `/autoraidinvite`
  - **Aliases:** `/ari`
  - **Arguments:** `<password>` (enables), `off` (disables)
  - **Description:** When enabled, will automatically invite a player to raid if they send a tell with an exact match
    to the password.

- `/autoinventory`
  - **Aliases:** `/autoinv`, `/ai`
  - **Description:** Drops whatever is on your cursor into your inventory.

- `/bandolier`
  - **Aliases:** `/ba`, `/band`
  - **Arguments:** `save <name>`, `load <name>`, `delete <name>`, `list`, `bag <bag_slot>`
  - **Example:** `/bandolier save agro` saves the current primary, secondary, range, ammo items
  - **Example:** `/bandolier load hh` swaps in the saved items and stores equipped gear in inventory
  - **Example:** `/bandolier delete slow` deletes an exist saved set
  - **Example:** `/bandolier bag 4` sets the bag in pack slot 4 (1 to 8, 0 to disable) as the preferred store spot
  - **Description:** Allows you to save and load bandolier sets
    - Works for primary, secondary, range and ammo slots
    - Primary and secondary always swap but range and ammo will not change if you save a set with both of them empty
    - All bandolier messages go to the Zeal->Bandolier chat filter, so a chat window can take them apart from
      Other; failed swaps (casting, cursor busy, no empty slot, item not found, etc.) print there in red
    - The item getting swapped out first tries to store in the slot of the swap in item, then in the location
      it was originally swapped in from (if available), then in the preferred bag if there is room, then in
      any inventory bag (starting from last) if there is room, then in a pack slot

- `/buffs`
  - **Description:** Outputs the players buff timers to the chat only if they are using OldUI.

- `/bluecon`
  - **Description:** Changes the blue con color to Zeal Color Button #15 which is in the Zeal Options window, Colors Tab.

- `/cancelbuff`
  - **Arguments:** `spellid [spellid] ...` (up to 5)
  - **Example:** `/cancelbuff 278 39 145` removes each listed buff
  - **Description:** Removes effects of beneficial spells that match the listed spellids

- `/classchatcolors`
  - **Aliases** `/clc`
  - **Example:** `/clc`
  - **Description:** toggles class-colorization of names in chat. Uses colors set in the raid window's options.

- `/classicclasses`
  - **Aliases** `/cc`
  - **Example:** `/cc`
  - **Description:** toggles classic classes in who and other areas.

- `/clearchat`
  - **Description:** Clears chat in old ui.

- `/clienthptick`
  - **Aliases** `/cht`
  - **Description:** Toggles client health tick (disabled by default in this client).

- `/clientmanatick`
  - **Aliases** `/cmt`
  - **Description:** Toggles client mana tick (disabled by default in this client).

- `/cls`
  - **Description:** Adds cls alias for clearchat.

- `/consentmonks`, `/consentrogues`, or `/consentclerics`
  - **Description:** Executes a /consent on all monks, rogues, or clerics in the raid.

- `/corpsedrag`
  - **Aliases:** `/drag`
  - **Arguments:** none, `nearest` (auto-targets nearest corpse for dragging)
  - **Description:** Attempts to corpse drag your current target. Use `/corpsedrag nearest` to auto-target.

- `/corpsedrop`
  - **Aliases:** `/drop`
  - **Arguments:** none, `all` (drops all corpses)
  - **Description:** Stop dragging your currently targeted corpse. To drop all use `/corpsedrop all`.

- `/dampenlev`
  - **Arguments:** `on`, `off`
  - **Description:** Selects dampened (on) or normal (off) levitation motion.

- `/fcd` (floating combat damage)
  - **Arguments:** none, `client font size #`, `font`
  - **Example:** `/fcd` toggles on and off
  - **Example:** `/fcd 6` sets it to use client font size 6
  - **Example:** `/fcd font arial_24` sets it to use custom font arial_24
  - **Description:** shows floating combat damage.

- `/follow`
  - **Arguments:** none, `zeal on`, `zeal off`, `distance <value>`
  - **Example:** `/follow` toggles on and off (normal client command)
  - **Example:** `/follow zeal on` turns on patched Zeal auto-follow mode (same as options tab)
  - **Example:** `/follow distance 5` sets the Zeal mode follow distance to 5 (default 15)
  - **Description:** adds /follow arguments that support enabling Zeal mode with adjustable distance. The
    Zeal mode disables rapid toggling of run mode and slow turning to improve /follow reliability. It also
    adds pitch control.

- `/fov`
  - **Arguments:** `int`
  - **Example:** `/fov 65`
  - **Description:** changes your field of view with a value between 45 and 90.

- `/help zeal`
  - **Description:** Shows the custom Zeal commands.

- `/hidecorpse`
  - **Arguments:** `looted` (hides after looting), `npc` (hides npcs only), `showlast` (unhides last hidden corpse)
  - **Aliases:** `/hideco`, `/hidec`, `/hc`
  - **Example:** `/hidecorpse looted`
  - **Description:** Adds extra arguments and aliases to built in /hidecorpses command.

- `/inspect target`
  - **Description:** adds target argument to /inspect, this just inspects your current target.

- `/labels`
  - **Arguments:** `showtargetspawnid` (toggles visibility of the spawn id in the target name eqtype 28)
  - **Arguments:** `showtargetdistance` (toggles visibility of the target distance (if less than 250) in eqtype 28)
  - **Arguments:** `showstatcaps` (toggle highlighting existing capped stats; off by default)
  - **Arguments:** `statcapcolor [R G B | RRGGBB | reset]` (set or report cap highlight color)
  - **Arguments:** `statcaps` (report detected stat caps and relevant AA ranks)
  - **Arguments:** `bonuses` (report estimated regeneration, mana regeneration and haste breakdown)
  - **Description:** UI label settings.

- `/lead`
  - **Arguments:** none, `open` (reports raid groups with open slots), `all` (lists all raid groups)
  - **Description:** prints out your current group leader (and raid leader if in raid).

- `/leftclickcon`
  - **Arguments:** `on`, `off`
  - **Description:** Enables (on) the generation of a consider message when left clicking (like right).

- `/linkall`
  - **Arguments:** none (pastes into active chat); `compact`; or `rs` (rsay), `gs` (gsay), `gu` (guildsay), `ooc`, `auc`, `say` with second argument being optional appended text.
  - **Description:** prints item links if looting window is open. The first argument options route directly to channel for macros, and second argument is optional text that will be appended to each message.
    The `compact` argument will toggle a setting that collapses duplicate items and appends a `(count)` value to them.

- `/loc noprint`
  - **Description:** adds noprint argument to /loc, this just sends loc directly to your log.

- `/locktogglebagslot`
  - **Arguments:** `# (1 to 8 = inventory slot #, 0 = disable)`
  - **Description:** Locks an inventory bag open (toggle containers keybind will not close).

- `/log`
  - **Arguments:** `on`, `off`, `output text message with percent converts`
  - **Description:** if first argument is not `on` or `off`, it copies the rest of line to the log directly.

- `/lootall`
  - **Description:** loots all items from a corpse if looting window is open.

- `/lootctrl`
  - **Arguments:** none (toggles), `on`, `off`
  - **Description:** controls the requirement to hold ctrl down to enable right click looting

- `/lootlast`
  - **Arguments:** `item_id_#`, `item_link`, or `0` to disable.
  - **Description:** specifies an item ID that will be left as the last item when using /lootall on your corpse 

- `/map`
  - **Arguments:** `on`, `off`, `size`, `alignment`, `marker`, `background`, `zoom`, `poi`, `labels`, `level`, `ring`, `grid`, `loc`
  - **Example:** See In-game map section below
  - **Description:** controls map enable, size, labels, zoom, and markers

- `/melody`
  - **Arguments:** `song gem #s or bard song click items (maximum of 5)`, `resume`
  - **Aliases:** `/mel`
  - **Example:** `/melody 1 4 2 3` - Cycles through spell gems 1, 4, 2, 3.
  - **Example:** `/melody 1 2 2.3 3` - The third step of the cycle clicks the item in bag 2, slot 3 (`/useitem` numbering).
  - **Example:** `/melody 1 2 3 0.10 4` - Clicks the item in slot 10 (Ranged, bag = 0 for equipped + `/useitem` numbering).
  - **Example:** `/melody 1 2 Breath 3` - Clicks the first item clicky whose name starts with `Breath`.
  - **Example:** `/melody resume` - Resumes an interrupted melody at the interrupted song index.
  - **Description:** plays songs in order until interrupted in any fashion. Items with bard song effects
    are played by the same path as a queued `/useitem` and are selected by using either the inventory
    location specified by `bag.slot` or by a case sensitive name match.  The `bag.slot` uses bag == 0
    for the 0-29 equipment locations (ie, `0.10` for the ranged slot) or bag 1-8 for the inventory packs.
    The name match finds the first clickable item that starts with the search phrase. Use underscores for
    spaces in item names (`Composers_Chestplate`).

- `/mouseover`
  - **Arguments:** `on`, `off`, `width [pixels]`, `height [pixels]`, `shiftscroll [always|smart]`
  - **Example:** `/mouseover width 400` sets the maximum tooltip width to 400 pixels.
  - **Example:** `/mouseover height 0` resets the maximum tooltip height to the default.
  - **Example:** `/mouseover shiftscroll smart` lets the mouse wheel scroll tooltips without Shift, unless the parent window has a scroll bar (e.g. Merchant window).
  - **Description:** Toggles mouseover tooltips and shows or sets their maximum size. By default, shift + mouse wheel scrolls long tooltips.

- `/mystats`
  - **Arguments:** `none`, `info`, `<item_link>`
  - **Example:** `/mystats <item_link>` Prints out your current offensive stats if you were holding that item.
  - **Description:** prints out current stats values (mitigation, avoidance, offense, etc). On servers that send
    PoP-style item mod2 stats (shielding, spell shield, stun resist, strikethrough, avoidance, accuracy, combat
    effects, damage shield), it also prints their totals across your equipped items.

- `/nameplate`
  - **Arguments:** `colors`, `concolors`, `targetcolor`, `charselect`, `hideself`, `x`, `hideraidpets`, `showpetownername`, `targetmarker`, `targethealth`, `inlineguild`
  - **Arguments:** `targetblink`, `attackonly`, `healthbars`, `manabars`, `tickbar`, `castbars`, `castbarsplayers`, `zealfont`, `dropshadow`, `extendedshownames`
  - **Description:** toggles nameplate modes for adjusting colors (tints), text, and font as well as enabling hp and mana bars

- `/optchat`
  - **Arguments:** `rs`, `gs`, `rsgs` (sends to raid if in raid else group if in group)
  - **Description:** optionally broadcasts to raid or group if in one
  - **Example:** `/optchat rsgs CH on %t`

- `/outputfile`
  - **Aliases:** `/output`, `/out`
  - **Arguments:** `inventory | spellbook | quarmy | popflags | raidlist` `[optional_filename]`, `format [0 | 1]`, `hidepopflags`, `popflagsoncamp`
  - **Example:** `/outputfile inventory my_inventory`
  - **Description:**
    - `inventory` outputs information about your equipment, inventory bag slots, held item, and bank slots to a file.
    - `spellbook` outputs a list of all spell ids current scribed in your spellbook.
    - `popflags` sends `#popflags` and `#popflags 1` to `5` and saves the lines the server answers with to
      `<name>-PoPFlags.txt` about 3 seconds later (nothing is written if the server does not answer). The reply
      also shows in chat. Also done by the "Export data on /camp" option if `popflagsoncamp` is on.
    - `hidepopflags` toggles hiding the reply's own lines in chat (default off).
    - `raidlist` outputs a raid 'tick' with a list of players in the raid.
    - `format` sets the format of the export files (0 = default, 1 = new style with host tag)

- `/pandelay`
  - **Arguments:** `ms delay`, `none`
  - **Example:** `/pandelay 200`
  - **Description:** changes the amount of delay before left click panning will start to happen

- `/pipe`
  - **Arguments:** `string`
  - **Example:** `/pipe set a respawn timer for 30 seconds`
  - **Description:** outputs a string through the named pipe.

- `/pipedelay`
  - **Arguments:** `int`
  - **Example:** `/pipedelay 500`
  - **Description:** changes the delay between each loop of labels/gauges being sent out over the named pipe.

- `/pipeverbose`
  - **Arguments:** `None`
  - **Description:** toggles on/off extra output raid and group member info fields (hp, zone and
    the `appearance` object)

- `/pipespells`
  - **Arguments:** `all`, `detrimental`, `off`
  - **Example:** `/pipespells detrimental`
  - **Description:** sets which spell actions are sent over the named pipe (default `off`). With no
    argument it prints the current setting.

- `/pipeconsider`
  - **Arguments:** `on`, `off`, or none to toggle
  - **Description:** while a pipe is connected, considers each new NPC target (however it was targeted) so
    that a `consider` message is sent without printing the consider message to chat.

- `/playerclickthru`
  - **Arguments:** `on`, `off`
  - **Description:** Disables (on) left click targeting of other players (excludes self).

- `/protect`
  - **Arguments:** `on`, `off`, `value`, `item`, `<item_link>`, `list`, `cursor`, `worn`
  - **Example:** `/protect value 10` Protects against dropping or destroying items >= 10 pp
  - **Example:** `/protect list` Prints the list of currently protected items
  - **Example:** `/protect item 10931` Toggles protection from dropping, destroying, or selling the Crown of Rile (10931)
  - **Example:** `/protect <item_link>` Toggles protection from dropping, destroying, or selling the item_link item.
  - **Description:** Secondary protection against accidental loss of items. This should *not* be relied
          upon as the primary method of protection and you will not be reimbursed if it doesn't protect
          you from your own mistake.  Zeal intercepts the client calls to sell, destroy, or drop cursor
          contents and blocks the action if it is a non-empty container, the item_value is >= value (not
          checked for sell), or the item is on the protect list. It also protects against all trades to
          banker NPCs and trades of protected items or non-empty bags to NPCs (including pets). The
          enable, value, and protected list are stored per character with the list stored in the
          `./<character_name>_protected.ini` file.

- `/raidbars`
  - **Arguments:** `on`, `off`, `toggle`:  Enables or disables the raidbars \
                   `position <left> <top> [<right> <bottom>]`: Specifies rectangle to draw into (all screen coordinates) \
                   `grid <num_rows> <num_cols>`: Autocalculates right and bottom based on current font/bar size. \
                   `background <value>`: Sets the opacity of the position rectangle (0 to 100 = invisible to solid) \
                   `font <filename>`: Selects the font to use for names \
                   `<barheight | bardwidth> <value>`: Sets HP bar height or width (0 = autoscale, clamped to sane values) \
                   `clickable <on | off>`: Enables or disables click targeting with raidbars \
                   `groups <on | off | toggle>`: Switches between listing by class prioritization or by groups \
                   `showall <on | off>`: Class mode: Disables health thresholding, Group mode: Shows empty slots \
                   `autoregroup <on | off>`: Auto-regroups raid members to their former group when they rejoin the raid \
                   `never <classes list>`: Never shows classes in the list (class prio mode only) \
                   `always <classes list>`: Like showall but only applies to classes in list (class prio mode only) \
                   `priority <classes list>`: Sets listing order of classes (class prio mode only) \
                   `filter <classes list>`: Shows classes only if HP <= threshold value (class prio mode only) \
                   `threshold <value>`: Sets the filter threshold value (0 to 100%) \
                   `manage <on | off>`: When toggled on, sets /raidbars groups on, /raidbars clickable on, /raidbars showall on and also enables the following click modifier actions: \
                     Alt + Click: Kick to ungrouped \
                     Shift + Click: Promote to group leader (if in a group) or move to first empty group (if ungrouped) \
                     Control + Click: Move to another group (must control click on destination group #) \
  - **Example:** `/raidbars position 5 10` Constrains bars to a box from (x=5,y=10) to right and bottom screen edge.
  - **Example:** `/raidbars position 5 10 300 250` Constrains bars to a box from (x=5,y=10) to (x=300, y=250).
  - **Example:** `/raidbars showall on` Shows healthbars of all raid members (including 100% health, out of zone)
  - **Example:** `/raidbars always WAR PAL SHD ENC` These classes are always shown (even w/out showall on)
  - **Example:** `/raidbars never SHM NEC` These classes are never shown (even w/ showall on)
  - **Example:** `/raidbars priority WAR WIZ ENC PAL SHD` Shows those classes first then remaining classes
  - **Example:** `/raidbars filter SHM NEC` These classes are hidden if HP > threshold (if showall off)
  - **Description:** Supports enabling a class-prioritized or a by group list of raid members with health bars. The bars
          are drawn into a rectangular screen area specified by the position command (viewport compatible) where
          the upper left screen corner is (x=0, y=0) and x increases to the right, y increases to the bottom. It
          is recommended to first set the upper left with `/raidbars position <left> <top>` and then use
          `/raidbars grid <num_rows> <num_cols>` to calculate the right and bottom values. Re-run the grid
          command if the font or barheights or widths are changed. Setting `/raidbars background` to something
          like 70 will make the draw rectangle obvious.

- `/raidmove`
  - **Aliases:** `/rm`
  - **Arguments:** `int`
  - **Example:** `/raidmove 0` Moves targeted player to ungrouped.
  - **Example:** `/raidmove 1` Moves targeted player to group 1.
  - **Description:** Executes #raidmove command on the targeted player.

- `/raidmoves`
  - **Arguments:** `<name> <group 0-12 or lead>` (repeatable), `stop`
  - **Example:** `/raidmoves Bob 1 Sue 0 Joe lead` Moves Bob to group 1, ungroups Sue and promotes Joe.
  - **Example:** `/raidmoves stop` Drops any commands not yet sent.
  - **Description:** Queues a #raidmove or #raidpromote command for each name pair and sends them one per second.

- `/raidpromote`
  - **Aliases:** `/rp`
  - **Description:** Executes #raidpromote command on the targeted player.

- `/reloadskin`
  - **Description:** reloads your current skin using ini.

- `/replyconsent`
  - **Aliases:** `/rc`
  - **Description:** Executes a /consent on the last player to send you a tell.

- `/replyraidinvite`
  - **Aliases:** `/rri`
  - **Description:** Executes a "#raidinvite <player>" on the last player to send you a tell.

- `/resetexp`
  - **Arguments:** `` (none resets exp), `ding` (enables aa ding sound), `off` (disables ding sound)
  - **Example:** `/resetexp`
  - **Description:** resets the exp per hour calculations.

- `/rt`
  - **Description:** targets the last tell or active tell window player, also selects the player in your raid window

- `/run`
  - **Arguments:** none (toggles), `on` (run), `off` (walk)
  - **Description:** Controls run versus walk mode.

- `/selfclickthru`
  - **Arguments:** `on`, `off`
  - **Description:** Disables (on) click on self in third person and allows 'u' to activate doors.

- `/showhelm`
  - **Aliases:** `/helm`
  - **Arguments:** `on, off`
  - **Example:** `/showhelm on`
  - **Description:** Toggles your helmet.

- `/showlootlockouts`
  - **Aliases:** `/showlootlockout`, `/showlockouts`, `/sll`
  - **Description:** Shows you your current loot lockouts on supporting servers.

- `/shownames`
  - **Arguments:** `off`, `1` (first only), `2` (first+last), `3` (first+last+guild), `4` (everything), `5` (title+first), `6` (title+first+last), `7` (first+guild) 
  - **Arguments:** `raid` + any of the above arguments
  - **Description:** Extends default `/shownames` command to support options 5, 6, and 7. It also adds an optional `raid` mode that sets the
          `/shownames` mode automatically when joining a raid and then switches back to the normal setting when leaving a raid.
  - **Example:** `/shownames raid 1` Sets the nameplates of everyone to first name only when joining a raid.

- `/singleclick`
  - **Arguments:** none, `bag #` where 0 disables and 1-8 sets inventory bag #
  - **Description:** Toggles on and off the single click auto-transfer of stackable items to open
    give, trade, or crafting windows. It only activates when either ctrl or shift are held down.
    The `bag #` sets the target tradeskill inventory target if no world trade/tradeskill windows
    are open. Set # to zero to disable (default). The # is not a persistent setting (clears on camp).
    Note: /singleclick will not work with `NO DROP` items to avoid unforeseen shenanigans
  - **Example:** `/singleclick bag 2` will set inventory slot bag 2 (1-8) as the target.

- `/sit`
  - **Description:** The /sit command now accepts "on" as an argument. Using "/sit on" will always make you sit, even if you are currently sitting. This matches the game's native "/sit off" which always makes you stand even if you are currently standing. The "/sit" command will continue to toggle sit/stand state if no argument is provided or if the argument provided is not on or off. Additionally, "/sit down" now works as well and will always make you sit, even if already sitting.

- `/sortgroup`
  - **Arguments:** ``
  - **Example:** `/sq` `/sq 1 2`
  - **Description:** sorts your current group members in the ui  using /sq 1 2 will swap players 1 and 2 in your group on your ui.

- `/spelleffects`, `/spellfx`
  - **Arguments:** `nosprites`, `bard <0, 1, 2, 3>`, `list`, `classic`, `default`, `<buff | heal> <classic | default | global>`, `lookup`, `override <Target Spell ID> <classic | default | Source Spell ID | reset>`, `override reset`
  - **Description:** Allows preventing the dpvs.dll crash and modifying spell effects.  Players may copy the effects for an individual spell from another source spell, change all spell effects to the classic ("old") style, or revert all changes to the deafult ("new") visuals used by the client. They optionally may change all 482 spells that have the "self-buff" effects to classic, which restores level milestone particle effects at levels 1, 24, and 39 (e.g. Minor Shielding just having green particles at level 1, green + orange at 24 which is used by default on Quarm regardless of level, and green + orange + blue particles at level 39).
  - **Example:** `/spelleffects nosprites`: Disables the minor sprite enhancement of the 180 songs (out of 4000)
    that can cause the dpvs.dll crash when `/showspelleffects on` is enabled
  - **Example:** `/spelleffects bard`: Sets the effects mode (0 = default, 1, 2, 3 = alternatives) of 14 bard songs
    (mostly resists and mana regen) to optionally be more subtle (0 is invisible with /showspelleffects off). Not affected by replace changes.
  - **Example:** `/spelleffects classic`: Changes the global spell effects to use the classic ("old") style with working particle level milestones at levels 1, 24, and 39.
  - **Example:** `/spelleffects default`: Reverts the global spell effects to the modern ("new) style used by default by the client. Level milestone particle effects for most spells are locked at level 24 regardless of character level.
  - **Example:** `/spelleffects buff classic`: Changes spell effects only for the effects commonly associated with the shielding buff category (e.g. Minor Shielding, Shield of the Magi, Dead Man Floating, Rune III, etc.) to the classic ("old") style with working particle level milestones at levels 1 (green particles), 24 (green + orange), and 39 (green + orange + blue).
  - **Example:** `/spelleffects heal default`: Reverts spell effects only for the effects commonly associated with the healing and regen category (e.g. Minor Healing, Complete Healing, Chloroplast, etc.) to the default ("new") style. Level milestone particle effects for all heals in this category will remain at level 1 regardless of level (simple blue particles from the hand).
  - **Example:** `/spelleffects lookup Ice C`: Returns the spell ids for all spells that have names that start with "Ice C" (like Ice Comet = 732).
  - **Example:** `/spelleffects override 732 classic`: Sets spell id 732's effects to use classic (overrides global setting)
  - **Example:** `/spelleffects override 732 384`: Sets spell id 732 to use the effects from 384 (uses classic or default based on current global setting)
  - **Example:** `/spelleffects override reset`: Reverts all individual spell override to use the global / group settings.

- `/spellset`
  - **Arguments:** `save <name>`, `load <name>`, `delete <name>`, `list`
  - **Example:** `/spellset save heals`
  - **Example:** `/spellset load nukes`
  - **Example:** `/spellset delete buffs`
  - **Description:** allows you to save and load spellsets

- `/spellid`
  - **Arguments:** `on`, `off` (none toggles)
  - **Description:** Adds a `Spell ID: <id>` line to spell info windows (spell gems, spellbook, buffs) and to
    mouseover spell tooltips, for tools that block or track buffs by id. Off by default.

- `/stopsong`
  - **Description:** Fixes a client bug so /stopsong doesn't desync from server with clickies.

- `/survey`
  - **Arguments:** `on`, `off`, `channel`, `new`, `response`, `results`, `share`
  - **Description:** Survey helper for polling raid groups. See /survey section below.

- `/swap`
  - **Arguments:** `<first_bag> <first slot> <second_bag> <second_slot>`
  - **Arguments:** `<first_bag> <first slot> <item_name_in_inventory_>`
  - **Description:** Swaps items between the two slots where bag = 0 to use inventory slots
       0 to 29 or bag = 1 to 8 to use bag slots 1 to 10. See /useitem for inventory slots.
       The cursor must be empty and the character not busy casting, banking, trading, etc.
  - **Example:** `/swap 0 12 4 1`: Swaps the primary weapon slot with bag 4 slot 1.
  - **Example:** `/swap 0 7 Cloak of Flames`: Swaps back slot with Cloak of Flames from inventory.

- `/tag`
  - **Description:** adds an optional text tag to the top of a target NPC's nameplate
    (requires Zeal fonts nameplate mode) and an optional shape above it.
    See the [Tagging](#Nameplate-tagging) section for more details.

- `/target`
  - **Aliases:** `/cleartarget`
  - **Description:** acts as normal /target unless you provide no argument in which case it will clear your target.

- `/targetprevious`
  - **Description:** Switches to previous target (can toggle last two like keybind).

- `/targetring`
  - **Arguments:** `size`, `indicator`
  - **Example:** `/targetring 0.25`
  - **Example:** `/targetring indicator` toggles auto attack indicator.
  - **Description:** toggles targetring on/off.

- `/tellconsent`
  - **Aliases:** `/tc`
  - **Description:** Sends a 'Consent me' tell to the owner of the currently targeted corpse. Will automatically
                     target the nearest player corpse within a distance of 50 if no active target.

- `/tellwindows`
  - **Description:** Toggle tell windows. 

- `/tickreverse`
  - **Description:** Swaps the direction of the server tick gauge.

- `/timer`
  - **Arguments:** `int`
  - **Example:** `/timer 10`
  - **Description:** holds the last hotbutton pressed down for the duration (decisecond like /pause).

- `/timestamp`
  - **Arguments:** `0`, `1`, `2`, `3`
  - **Aliases:** `/tms`
  - **Description:** Shows message timestamps in chat windows.  0: Off, 1: Long [hh:mm:ss tt], 2: Short [HH:mm], 3: Short+Secs [HH:mm:ss]

- `/tooltipall`
  - **Description:** Toggle showing all open containers tooltips when holding alt.

- `/tooltiptimer`
  - **Aliases:** `/ttimer`
  - **Arguments:** `int`
  - **Example:** `/ttimer 500`
  - **Description:** change the delay in which a tooltip pops up on mouse hover.

- `/trade`
  - **Aliases:** `/opentrade`, `/ot`
  - **Description:** Opens a trade window with your current target.

- `/triggers`
  - **Description:** Supports very simplistic countdown timers from chat parsing triggers.
     See the [Triggers](#Triggers) section for more details.

- `/uicursor`
  - **Arguments:** `on`, `off` (no argument toggles)
  - **Description:** Enables (on, the default) or disables drawing an arrow mouse cursor while the UI is hidden (F10).
     The game stops drawing its own cursor in that mode, so this makes it possible to see where you are clicking.
     The cursor is not drawn during right mouse button mouse look or when the game window is not in focus.
     Saved in the ini file as `ShowCursorWithUiHidden` in the `[Zeal]` section.

- `/uierrors`
  - **Arguments:** `on`, `off`
  - **Description:** Sets (on) or clears (off) the enable for showing dialog messages for unknown xml errors.
 
- `/uilock`
  - **Arguments:** `on`, `off`
  - **Description:** Sets (on) or clears (off) the UI Lock value on primary game windows. Bag windows must be open to take effect.

- `/useitem`
  - **Arguments:** `slot_#`, `bag_# slot_#`, or `partial_name` (+ optional `quiet` that suppresses failure details)
  - **Description:** Activates a click effect on inventory items
    - Zeal click from inventory must be enabled to use click effects within bags
    - The partial name search is case sensitive
    - The zeal `/useitem` will queue into melody (unlike eqgame.dll's `/use, /useexact`)
  - **Example:** `/useitem 16 quiet` activates click effect on BP and suppresses some warnings
  - **Example:** `/useitem 8 3` activates click effect on the third slot of bag 8
  - **Example:** `/useitem Journeyman` searches inventory for first ready to click item that starts with `Journeyman`

- `/zeal`
  - **Arguments:** `version`
  - **Description:** Shows the version of zeal.

- `/zealcam`
  - **Aliases:** `/smoothing`
  - **Arguments:** `x y 3rdperson_x 3rdperson_y`
  - **Example:** `/zealcam 0.7 0.2 0.7 0.2` if 3rd person arguments are not supplied, the first x and y are applied to both
  - **Description:** Toggles Zeal's mouse look smoothing methods, the first 2 arguments are first person sensitivity, and the last 2 are for 3rd person

- `/zealinput`
  - **Description:** toggles the zeal input setup for any input in game, giving you a more modern input
     - ctrl+c, ctrl+v, left, right, shift left+right for highlighting, home, end, etc
     - enhanced tab completion for /tell, /t, and /consent

___
### Key Binds

Per character keybinds are supported through an option in the Zeal General Tab. When enabled the
keybinds are stored in a `"[Keymaps_<name>]"` section of the client.ini file. Each character starts
with the default keybinds and Zeal does not support copying keybinds from one profile to another.
Manual editing of the ini file is required to copy from old section to the new section to reuse binds.

#### Additional available binds Added to Options->Keyboard
- Cycle through nearest NPCs
- Cycle through nearest PCs
- Assist
- Strafe Right
- Strafe Left
- Auto Inventory
- Toggle open all containers
- Toggle last 2 targets
- Reply target
- Pet Attack
- Pet Guard
- Pet Follow
- Pet Back
- Pet Sit
- Pet Health
- Pet Hold
- Do /loot (targeted corpse)
- Slow turn left
- Slow turn right
- Auto Fire
- Buy / sell stack
- Close all tell windows
- Close most recent tell window
- Target nearest pc corpse
- Target nearest npc corpse
- Cycle through nearest pc corpses
- Toggle map on/off
- Toggle through map default zooms
- Toggle through map backgrounds
- Toggle through map label modes
- Toggle up or down through visible map levels
- Toggle map visibility of raid members and member names
- Toggle map visibility of grid lines
- Toggle map interactive mode (internal overlay)
- Toggle nameplate colors for players on/off
- Toggle nameplate con colors for npcs on/off
- Toggle nameplate for self on/off
- Toggle nameplate for self as X on/off
- Toggle nameplate for raid pets and your pet on/off
- Toggle nameplate for players pet owners name on/off
- Toggle nameplate choices that are shown at character selection screen on and off
- Toggle target nameplate color on and off
- Toggle target nameplate marker on and off
- Toggle target nameplate health on and off
- Hotbar Page 10 Slot 1 through Slot 10 (presses a page 10 hotbutton without changing the visible page)
- Social Page 10 Slot 1 through Slot 12 (runs a page 10 social macro without changing the visible page)

---
### Advanced input (/zealinput) including tab completion
- Enables copy (ctrl+c), paste (ctrl+v)
- Enables left, right, shift + left and shift + right for highlighting, home, end etc
- Enables enhanced tab completion for /tell, /t, and /consent
  - `/tell<tab>`, `/tell <tab>`, `/tell name <tab>` cycles tell history list like default client
    - Tell history cycling mode will result from a reply keybind (`r`) 
  - `/tell start_of_name` triggers a search across tell history, raid, and zone
     to populate a new cycle list (tab or shift-tab) which is printed to chat
    - Any key besides tab or shift will clear the search cycle list

## Chat filtering
- Adds additional chat filtering options under the Zeal submenu that includes things like:
  - Random, loot, money, Pet chat & damage, Melee specials, Other damage shield, Zeal Spam, Bandolier
- Supports reporting damage taken by NPCs from damage shields and spell damage from other
  players if the 'Others non-melee' option is enabled
  - Spell damage by others is routed to the Spells->Others channel
  - Damage shield is routed to the Zeal->Other Damage Shield channel
- Note that self generated spell damage goes to Spells->Non Melee Hits for direct damage
  and to Spells->Worn Off for damage over time

## Right click to equip item and Right click to use from inventory
- Enabled in Zeal general options
- Must be in your bags.
- Will equip to an empty slot when available.
- Equip Priority: Primary, Secondary, Range, Chest, Legs, Head, Arms, Hands, Feet,
  Shoulders, Back, Neck, Face, Waist, WristLeft, WristRight, EarLeft, EarRight, RingLeft,
  RingRight, Ammo
- Can hold Shift (2nd) / Ctrl (3rd) / Shift+Ctrl (4th) to equip the item to alternate slots
  if it can be equipped in several slots in the list.
- If Zeal `Click from inventory` is enabled, then the state of the Alt key matters
  - If the `Click requires Alt` is enabled then the primary right click to equip
    works normally, otherwise the right click activates clicks and the Alt key
    must be held down for the primary right click to equip action
- The `Click from inventory` will queue items into melody when active

## Triggers
- Supports a very simplistic visible timer countdown display based on char parsed trigger events
  - This is not a replacement for GINA or eqlogparser and is unlikely to be expanded
- Supports the following commands:
  - `/triggers on`, `/triggers off`: Enables or disables trigger monitoring. The on reloads the file.
  - `/triggers load [filename]`: Loads triggers from a file. If filename is blank, uses default
     per character trigger file (`<name>-Triggers.txt`). If not blank and the load is successful,
     the filename becomes the new default for the character.
  - `/triggers clear`: Clears list of active trigger events.
  - `/triggers list`: Lists the loaded trigger and active events.
  - `/triggers font <fontname>`: Sets the font to use for events list (default is `arial_12`)
  - `/triggers position <x> <y>`: Sets the upper left offset of the events list on screen.
- Triggers file format: Five columns delimited by four `^` symbol
  - Column 1: "Arm", "Clear", or "Refresh" (arms a trigger that clears any active with same label)
  - Column 2: Label for event in display (also used by Clear to Clear an event)
  - Column 3: Pattern matching expression (c++ std::regex, don't get fancy, no sanitization)
  - Column 4: Duration in seconds
  - Column 5: Color in hex ARGB (0xffffffff = white, 0xffff0000 = red)
 - Example that sets a 60 sec countdown when a charm lands and clears early if breaks:
   - `Add^Charm^.*'s eyes glaze over.^60^0xff00ff00`
   - `Clear^Charm^Your charm spell has worn off.^0^0`

## Nameplate tagging
- Controlled through either the `/tag` command or Nameplate tab options
- Requires enabling both Nameplates Zeal fonts and tags (`/tag on`)
- Tagged NPC nameplates use either the dedicated `Tagged` color or if targeted the `Target` color
- Tagged nameplates have a matching implicit colored arrow added if `Default tag arrow` is set
- Corpses (NPC and player) can be tagged too. A corpse only shows tags set after the death, so a tag the
  mob had in life does not carry over to its corpse
- Tags can be set locally or broadcast to others through rsay, gsay, or a joined chat channel.
  - The `rsgs` option will broadcast to rsay if in a raid, else gsay if in a group, else to local (self only). 
  - `/tag <rsay | gsay | rsgs | chat | local> <tag_text>`
  - Note: % replacement commands (%t, %n) aren't supported in `<tag_text>`
  - A <tag_text> == `clear` will clear the tags of everyone receiving it
  - The <tag_text> message supports special prefixes:
    - `+` to append tag text (must be first character, does not impact explicit shape)
    - `-` to erase existing tag text (must be first character, does not impact explicit shape)
      - Note: Using `-` by itself erases all existing tag text, using `-phrase` removes an existing
        exact text field match with `phrase`, `-^?^phrase` replaces all existing text with `phrase`
    - `@` alternative to `+` that also removes the <tag_text> from all other nameplates
    - `!` replaces existing tag text with <tag_text> and removes it from all other nameplates
    - `^?^`: to set an explicit shape over the nametag where `?` can be one of (case-insensitive):
      - Colored arrow: (`R` = red, `O` = orange, `Y` = yellow, `G` = green, `B` = blue, `W` = white)
      - Green pet paw symbol: `P`
      - Red stop sign (octagon): `S`
      - Clear any existing shape: `-`
- Tags can be cleared with:
  - `/tag clear`: Clears tag from current target if there is a target else all tags
  - `/tag local -`: Clears text only from current target locally (can also gsay, rsay, chat)
  - `/tag local ^-^`: Clears shape only from current target locally (can also gsay, rsay, chat)
- Chat channel support / usage
  - Note: Zeal does not autojoin the channel at boot. Use `/tag channel`, `/tag join`, or autojoin.
  - `/tag channel <name>` broadcasts a special message to rsay (if in raid) else gsay (if in group) 
    that will trigger other clients to autojoin `<name>`.  `<name>` must start with `ZT`.
  - `/tag join <name>` joins the chat channel for broadcasting and receiving tags
    - If `<name>` is omitted, it joins the last chat channel previously used
- Broadcast messages can be filtered by setting `/tag filter on`
  - This routes received messages to the `Zeal Spam` chat filter channel
  - Allows the use of `/tag suppress on` to completely squelch the broadcasts
  - Allows the use of `/tag prettyprint on` to abbreviate the broadcast messages
    - Note: Must receive a language with skill = 100 and /filter badword must be off
    - Enabling prettyprint will disable the badword filter (non-persistently)
- The tag text of the current target can be added as a tooltip to the target window by 
  setting `/tag tooltip on` (there is also an alignment option in Nameplate tab)
- Tag text can be used for targeting with `/tag target <text>` where
  - Matches `<text>` against each tag text field after splitting by delimiter (' | ')
  - Requires the NPC to be tab targettable to succeed
  - Targets closest NPC if multiple matches
- International keyboard support:
  - Nameplate Tab Alternate Symbols options allows `*` in place of `^`.
- Tags can be kept through zoning, a character switch and a client crash with `/tag persist on` (default off)
  - Tags are saved to `<character>_tags.txt` in the EverQuest folder when they change
  - A saved tag returns when a mob with the same zone, spawn id and name appears again
  - A player's tag is saved by name instead, since a player gets a new spawn id on each zone-in
  - Saved tags are dropped when cleared, when the mob dies, or 3 hours after they were last seen
  - While off, tags are not saved or loaded

### Tagging Examples
  - `/tag rsay Assist me` broadcasts a raid-wide tag that sets 'Assist Me'
  - `/tag rsay +TASH` appends ' | TASH' to the tag text (does not affect explicit shape)
  - `/tag rsay ^p^` adds an explicit paw shape above the target for all raid members
  - `/tag rsay -` clears text but leaves shape if explicitly set
  - `/tag rsay ^-^` leaves text but clears the shape
  - `/tag rsay +^Y^OFFTANK` appends ' | OFFTANK' to the tag text and adds explicit yellow arrow shape
  - `/tag gsay clear` broadcasts a special message to clear all group members' tags
  - `/tag clear` clears target tag if target else all tags on local client


## Polling of raid using /survey
### Usage by Zeal-enabled raidmembers:
#### Configuration:
- All raid members should execute `/survey on` to enable (persistent setting only needed once)
  - When on, Zeal monitors for the special survey message to enable auto channel joining & auto
    opening of the dialog box as well as accumulate poll results.
- The originator of questions needs to specify the response chat channel using `/survey channel <name>`
  - The `<name>` must start with a `survey` prefix (e.g., `/survey channel survey123`)
  - The channel name is also persistent and only needs to be set once
  - Use a unique suffix to avoid response collisions with other /survey parties
  
#### Polling:
`/survey new <question>` starts a new survey.
  - This generates a raidsay message `ZEAL_SURVEY | <channel> | <question>` that is detected by
    Zeal when in the raid
  - If /survey is enabled, Zeal will join the chat channel to send the response
  - Zeal then opens a dialog box for raid members to respond and sends the answer to the chat channel
    as `ZEAL_RESPONSE | <answer>`
    - Answers besides yes/no from the dialog can be sent with `/survey response <answer>`
  - Zeal monitors the survey chat channel and accumulates the responses (and snuffs all messages)

`/survey results` will print the results of the poll to local chat
  - Counts up each unique response with a list of first 25 names
  - Also reports a count and list of up to 25 raid members who didn't respond

`/survey share` prints the summary results (no names) to /raidsay

### Usage by non-Zeal raidmembers
In order to participate, they can manually watch for the ZEAL_SURVEY raid messages and then
manually join the chat channel and send their response by sending a message to the channel:
`/# ZEAL_RESPONSE | <answer>` where # is the chat channel. Zeal users can share the tallied results.
Note that the joined response chat channel will not be filtered by Zeal so it will get spammy.
They could leave after submitting their response to avoid it.

___
### UI
- **Gauge Type's**
  - `23` EXP Per Hour
  - `24` Server tick timer
  - `25` Global cast recovery countdown timer
  - `26` to `33` Recast recovery countdown timers for spell0 - spell7
  - `34` Attack (melee/range) recovery timer
  - `35` AA Exp Per Hour

- **Label Type's**
  - `80` Mana/Max Mana
  - `81` Exp Per Hour Percentage
  - `82` Owner of target (if pet)
  - `83` Count of empty inventory slots
  - `84` Count of all inventory slots
  - `85` Count of filled inventory slots
  - `86` AA Exp Per Hour Percent
  - `87` Distance to target (blank when there is no target or it is 250 or more units away)
  - `88` Target level (blank for corpses and /anonymous or /roleplay players)
  - `89` Target class, short form such as `WAR` (blank for corpses and /anonymous or /roleplay players)
  - `124` Current Mana
  - `125` Max Mana
  - `134` Spell being casted
  - `135` Song Window Buff 1
  - `136` Song Window Buff 2
  - `137` Song Window Buff 3
  - `138` Song Window Buff 4
  - `139` Song Window Buff 5
  - `140` Song Window Buff 6
  - `150` Worn HP regeneration (raw/cap)
  - `151` HP regeneration from AAs
  - `152` HP regeneration from buffs
  - `153` Worn mana regeneration (FT, raw/cap)
  - `154` Mana regeneration from AAs
  - `155` Mana regeneration from buffs
  - `156` Effective normal haste / cap
  - `157` Effective overhaste
  - `158` Effective HP regeneration total (including base)
  - `159` Effective mana regeneration total (including base)
  - `160` Effective total haste, including overhaste
  - `161` Raw worn haste
  - `162` Eligible buff haste before the combined normal-haste cap

  - `163–168` Bonus ATK and estimated damage shield
  - `169–176` Raw worn Mod2 stats / reference caps
  - `177–186` Class-aware bonus stat labels
  - `187` Base HP regeneration per tick
  - `188` Base mana regeneration per tick (non-mana users: -)

  See [stat label documentation](docs/stat-labels.md) for formats, caps and limitations.

- **LootAllButton**
- **LinkAllButton** (w/option to select either `, ` or ` | ` delimiter)

- Option to select background zone at character select w/explore mode.

### Options UI 
- Separate Zeal options window that opens in parallel with the client window

---
### High resolution (4k) big fonts mode
- Primarily designed for running at native 4k resolution
- The larger fonts requires the use of custom 2x upscaled ui skins
- The "big fonts" mode is enabled if the active ui skin folder contains a file
  named `zeal_ui_skin.ini` in it (can be empty)
- Note: Big fonts are activated at boot and requires a client re-start to transition.
  - Quit and restart client after using /load or /reloadskin to a different mode

___
### Zeal pipes
- Zeal supports creating a namedpipe for streaming game updates to third party applications
- C# example: https://github.com/OkieDan/ZealPipes

#### Spawn ids
Messages that describe an entity carry that entity's spawn id, so a consumer can
key on a stable identity instead of a display name. This matters because spawns
of the same type share an identical name (`an orc warrior`), and the gauge
stream describes a target or pet with only a name and an HP per-mille value.

- `raid` (type 5) and `group` (type 6) members each carry `spawn_id`
- the `player` message carries `spawn_id` for yourself, plus:
  - `target_id` - the spawn id of your current target
  - `pet_id` - the spawn id of your pet

`target_id` and `pet_id` are omitted entirely when there is no target or no pet.

The `player` message also carries your pet's position, so a map consumer can draw it without you
targeting it:
- `pet_loc` - the pet's current position, same `{x, y, z}` shape as `location`
- `pet_heading` - the pet's current heading, same units as `heading`

Both are omitted when there is no pet or its entity can't be found. Unlike `target_loc` there is
no distance limit, since it is your own pet.

#### Raid and group appearance
With `/pipeverbose` on, `raid` (type 5) and `group` (type 6) members that are in the zone with you
carry an `appearance` object describing how they are rendered, so a consumer (a map or replay
viewer) can draw them as they look in game. All of it is what anyone looking at them sees.

- `race`, `gender`, `texture`, `size` - race, gender, body texture and model size (height scale)
- `face`, `hair_style`, `hair_color`, `beard_style`, `beard_color` - face and Luclin hair and beard
- `equipment` - array of 9 values in the same layout as `target_equipment`: the rendered material of
  the head, chest, arms, wrist, hands, legs and feet slots, then the primary and secondary item types
- `equipment_colors` - array of 7 values: the tint of each material slot as the client stores it,
  `0xRRGGBB` in the low 24 bits

`appearance` is omitted, like `spawn_id` and `loc`, for raid members who aren't in the zone.

#### Target descriptors
The `player` message also describes the current target, so that a consumer can
tell apart two spawns that share a name but are backed by different server
database rows (different level, class or loot). The spawn id alone cannot do
this, since it identifies a live entity rather than a database row.

- `target_name` - trimmed name, matching what eqtype 28 shows by default
- `target_type` - 0 player, 1 NPC, 2 NPC corpse, 3 player corpse
- `target_level`, `target_class`, `target_race` - the client's spawn descriptors
- `target_texture`, `target_gender`, `target_size` - how the target is rendered: body texture,
  gender and model size (height scale). Two spawns with the same name, level, class and race
  can still be separate database rows that differ only in these.
- `target_equipment` - array of 9 values: the rendered material of the head, chest, arms, wrist,
  hands, legs and feet slots, then the primary and secondary item types.
- `target_loc` - the target's current position, same `{x, y, z}` shape as `location`.
  Only included while the target is within 250 units of the player; omitted otherwise

These are omitted along with `target_id` when there is no target. `target_name`
is provided so that a consumer never has to parse eqtype 28, whose text is
formatting dependent (see `/labels showtargetspawnid`).

#### Death events
A `death` message (type 7) is sent for every death the client is told about, which is every death in
the zone. The chat log only shows a "has been slain" message for some of them, so a consumer that
tracks spawns (for example timers on mobs) cannot rely on the log to know when a spawn is gone.

```json
{ "spawn_id": 1234, "name": "a gnoll pup", "type": 1, "level": 12, "killer_id": 567, "killer_name": "Soandso" }
```

- `spawn_id` - the spawn id of the entity that died, matching `target_id` and the roster `spawn_id`s
- `name`, `type`, `level` - as for the target descriptors; omitted if the client did not know the spawn
- `killer_id` - the killer's spawn id, or 0 when the server reported no killer (e.g. a damage over time tick)
- `killer_name` - omitted when there is no killer or the client did not know it

#### Item displays
An `item` message (type 8) is sent each time an item display window is filled: clicking an item
link in chat, or inspecting an item in an inventory, bank, loot or merchant slot. It carries only
what the window itself shows, so a consumer can look the item up in its own database.

```json
{ "item_id": 13073, "name": "Bone Chips" }
```

#### Spell actions
A `spell` message (type 9) is sent for each spell action the client receives, so a consumer can tie a
"spell landed" chat message, which names the target but carries no spawn id, to the spawn it landed on.

```json
{ "spell_id": 1588, "source_id": 567, "source_name": "Soandso", "target_id": 1234, "target_name": "a gnoll pup", "success": true }
```

- The server sends one message to the caster, the target and nearby clients for every cast attempt,
  including resists, then a second one with `success` set only to the caster and the target. A
  bystander therefore only sees `success: false` messages.
- `source_name`, `target_name` - trimmed names, omitted if the client does not know the spawn
- `/pipespells` picks what is sent: `off` (default), `detrimental` (spells flagged detrimental only),
  or `all`. It's off until a user turns it on.

#### Consider events
A `consider` message (type 10) is sent when the server answers a consider of an NPC (`/consider`, the
consider key or `/leftclickcon`). The faction standing toward the player is only known to the client
through these replies, and the chat text is the only other place it shows up.

With `/pipeconsider on`, Zeal considers every new NPC target itself and keeps those replies out of chat,
so a consumer gets the standing of whatever is targeted without the chat filling with consider messages.
Considers the player makes still print as usual (so with `/leftclickcon` also on, clicks still print).

```json
{ "spawn_id": 1234, "name": "a gnoll pup", "faction": 9 }
```

- `spawn_id` - the spawn id of the NPC that was considered, matching `target_id`
- `name` - as for the target descriptors
- `faction` - 1 ally, 2 warmly, 3 kindly, 4 amiable, 5 indifferent, 6 apprehensive, 7 dubious,
  8 threatening, 9 scowls

The standing is the server's answer at that moment, so it reflects the player's current illusion,
invisibility, faction buffs and whether the NPC is already engaged. No message is sent for players.

---
### Tick Timer

Adds a Gauge (Type 24) that supports drawing a server tick timer natively in the UI.

The gauge drain/fill style can be swapped using `/tickreverse`.

The tick event is also logged to the Zeal Pipe, in addition to the gauge value:
- `{ "type": 0, "text": "Tick" }`

---
### Building
#### Github official release builds
1. Commit an updated, unique ZEAL_VERSION in Zeal/zeal.h that will be used as the release tag.
2. Go to the "Actions" tab of the Github workspace
3. Select the "Create Manual Release" workflow on the left
4. Click the drop-down menu on the right top side titled "Run workflow"
5. Select the branch with the commit to be released
6. Add a summary description that will be prepended to the change log notes
7. Click the green "Run workflow" button
8. After the green checkmark appears, go back to the main workspace and verify the content of the new release tag.

#### Local builds
Build in `Release` `x86` (32bit) mode using Microsoft Visual Studio 2022 (free Community edition works)

---
### Creating Fonts (advanced users)
Zeal advanced users can create their own fonts to use with Zeal in addition to those that come with zeal install.
The custom created fonts can be used with the following Zeal features:
*  Floating Combat Damage, Maps, and Nameplates

#### Generation of new font files:
Zeal uses 'spritefont' files generated by MakeSprintFont.exe, a Microsoft windows command line tool.
  - https://github.com/microsoft/DirectXTK/wiki/MakeSpriteFont
  - Click on Downloads@Latest
  - Example command line:
   `./MakeSpriteFont "Arial" /FontStyle:Bold /FontSize:30 /TextureFormat:CompressedMono arial_bold_30.spritefont`
  - Copy the new fonts to the `uifiles/zeal/fonts` folder
  - It will now be selectable from the combobox in game next time the options window is opened
  - Note: You will need to manually back up these fonts when updating Zeal if erasing the uifiles folder

---
### Nameplate Options
#### Setup and configuration
Zeal includes options for players to adjust Player Nameplates and NPC Nameplates in game.
In addition, Skeletons now show a Nameplate. (Client Skeleton Nameplate Bug Fix)
Necromancers will now have an easier time finding their corpses.

The nameplate is controlled through three interfaces:
* Dedicated Zeal options window tab (requires `zeal\uifiles`, see Installation notes above)
* Key binds for nameplate options (configure in Options->Keyboard->Target)
* The /nameplate commands described below

#### Enabling Disabling Nameplate Options
The Zeal Nameplate options tab is the primary interface, but the redundant commands below are available:
* `/nameplate colors` - Toggles Nameplate Colors for Players on and off
* `/nameplate concolors` - Toggles Nameplate Con Colors for NPCs on and off
* `/nameplate hideself` - Toggles Player Nameplate on and off
* `/nameplate x` - Toggles Player Nameplate as X on and off
* `/nameplate hideraidpets` - Toggles Raid member Pets Nameplate on and off
* `/nameplate showpetownername` - Toggles Players Pet Owner on Nameplate on and off
* `/nameplate charselect` - Toggles Nameplate Choices Shown at Character Selection Screen on and off
* `/nameplate targetcolor` - Toggles Target Nameplate Color on and off
* `/nameplate targetblink` - Toggles blinking of target nameplate on and off (rate controlled by targetring slider)
* `/nameplate attackonly` - Limits blinking of target nameplate to only when auto-attack is on
* `/nameplate targetmarker` - Toggles Target Nameplate Marker on and off
* `/nameplate targethealth` - Toggles Target Nameplate Health on and off
* `/nameplate targethealth` - Toggles Target Nameplate Health on and off
* `/nameplate inlineguild` - Toggles guild name appearing inline or on a separate line
* `/nameplate zealfont` - Toggles internal client or custom Zeal fonts
* `/nameplate dropshadow` - Toggles drop shadowing on Zeal fonts
* `/nameplate castbars` - Toggles a cast progress bar under NPC nameplates and your own (Zeal fonts only)
  - Your own bar uses the client's cast timer, so haste, focus and AA reductions are included.
  - NPC bars use the base cast time the server sends with the "begins to cast" message, so an NPC
    with a cast time reduction (e.g. a level 51+ hybrid class casting a detrimental spell) finishes
    early and the bar clears when the spell lands. An interrupted or fizzled cast is only reported
    in chat, so its bar runs until the base cast time ends.
* `/nameplate castbarsplayers` - Also shows cast bars for other players (requires `castbars`)
  - Player bars use the base cast time too, but player focus effects and AAs are not known to the
    client, so a reduced cast finishes before the bar does. The bar clears when the spell lands.
* `/nameplate extendedshownames` - Toggles availability of /Shownames 5, /Shownames 6, and /Shownames 7

#### Changing the Color of Nameplates
Zeal allows players to change the colors of the Nameplates of Players and NPCs in game.
The Color Selector is available in the Zeal Colors Tab of the Zeal Options menu.
The following 19 Nameplate Colors can be changed to custom colors.
* AFK, LFG, LD, MyGuild, Raid, Group, PVP, Roleplay, OtherGuilds, DefaultAdventurer
* NPC Corpse, Player Corpse, GreenCon, LightBlueCon, BlueCon, WhiteCon, YellowCon, RedCon, Target Color

#### Default Colors of Nameplates when using Nameplate Colors system
* 1 - AFK - Orange                   
* 2 - LFG - Yellow                   
* 3 - LD - Red                       
* 4 - MyGuild - White Red            
* 5 - Raid - White Light Purple   
* 6 - Group - Light Green           
* 7 - PVP - Red              
* 8 - Roleplay - Purple       
* 9 - OtherGuilds - White Yellow    
* 10 - DefaultAdventurer - Default Blue
* 11 - Npc Corpse - Black
* 12 - Players Corpse - White Light Purple
* 13 - Green Con NPCs - CON_GREEN
* 14 - LightBlue Con NPCs - CON_LIGHTBLUE
* 15 - Blue Con NPCs - Default DarkBlue is lighter than CON_BLUE
* 16 - White Con NPCs - CON_WHITE
* 17 - Yellow Con NPCs - CON_YELLOW
* 18 - Red Con NPCs - CON_RED
* 19 - Target Color - Default Pink

#### Zeal Nameplate Font Choices and Drop Shadow option
1. The Zeal Nameplate tab now supports selecting custom "spritefont" formatted bitmap font files
 to choose which font your Zeal Nameplate has. Using this option turns off the normal Nameplate
 and replaces it with the Zeal Nameplate. There will be some variation in the location of the custom
 Zeal nameplate versus the client.
2. The Zeal Nameplate tab now offers a Drop Shadow option when using custom fonts for Nameplates.
  This option makes the font more visible by adding a black shadow behind the text.

A few sizes of arial font and arial_bold font are included with Zeal install and accessed through the
options tab combobox. See above for notes on how to generate new fonts.

---
### In-game Map
#### Map data source
The map data was sourced from Brewall's maps: https://www.eqmaps.info/eq-map-files/ with minimal
modifications (see README.md in zone_map_src). As a result there are some out of era points of interest.

#### Setup and configuration
Zeal includes an integrated in-game map that contains the Brewall map data for
all zones through Planes of Power. The map is drawn into the game's DirectX viewport
as part of the rendering sequence and is by default not 'clickable' (see interactive mode below).

The map is controlled through four interfaces:
* Dedicated Zeal options window tab (requires `zeal\uifiles`, see Installation notes above)
* Mouse interactions (external window or internal window in interactive mode)
* Key binds for frequent map actions (configure in Options->Keyboard->UI)
* The /map command

The defaults are updated when adjusting settings in the Zeal options map tab. The size and
position of the internal map window is stored as part of the UI_character.ini files like normal
game windows. The key binds and /map commands create temporary changes unless the
`/map save_ini` command is used.

It is recommended to use the Options tab to adjust the basic map settings to the preferred
defaults (background, labels, names, marker sizes) and then use the keybinds for more
frequent map adjustments (on/off, toggle zoom, toggle backgrounds, toggle labels,
toggle visible levels).  The /map commands include extra options like poi search.

#### Enabling the map
* Zeal options checkbox
* Key bind: "Toggle Map" - Toggles map on and off (recommend 'm')
* Command examples:
  - `/map` - Toggles map on and off
  - `/map on` - Turns map on
  - `/map off` - Turns map off

#### Map size, position, and alignment
The external map window (see external map window below) can be moved and resized like a standard window.

The internal map operates in two modes.  In interactive mode, the map is framed by a
standard client window that allows it to be positioned and sized. When disabled, the
map draw viewport is fixed and transparent to the mouse. See Interactive Mode below
for more details.

The internal map size and position can also be controlled by the `/map size` command.
The content is drawn to fit within a rectangular viewport defined by a top left corner,
a height, and a width specified as a percentage of the game window dimensions. The
map viewport is relative to the game window and independent of the game /viewport,
so the map can be placed anywhere in the game window.

The zones have different aspect ratios, so some zones will scale to fill the height
and others the width.  The map alignment setting (top left, top center, top right)
controls where the map is drawn when it is height constrained.

* Zeal option enables for interactive mode or external window and a combobox for alignment
* Command examples:
  - `/map size 2 3 50 60` map window top=2% left=3% height=50% width=60% of game window dimensions
  - `/map alignment center` aligns the aspect ratio constrained map to the top center of the viewport

#### Map background
The map supports four different options for the map background for contrast enhancement:
clear (0), dark (1), light (2), or tan (3).  Additionally, it supports alpha transparency.

* Zeal options combo box for map background and slider for setting alpha as a percent
* Key bind: "Toggle Map Background" - toggles through the four settings
* Command examples:
  - `/map background 1` sets the background to dark with no change to alpha
  - `/map background 2 40` sets the background to light with 40% alpha

#### External map window
The map has simple support for opening an external window outside of the game client window.
This window can be moved and resized like a standard window. See interactive mode for other 
mouse inputs. The map content is controlled with the normal map key binds. Use the save_ini
command to store the current size and position as the default.

* Zeal options checkbox
* Command examples:
  - `/map external` - Toggles map between internal overlay and external window
  - `/map save_ini` - Stores the current external window size and position (and other settings)

If the map content looks pixelated, the monitor may be set to a DPI scaling greater than 100%.
Note that the game application itself does not properly handle this. To workaround, set the 
Windows override to tell the OS that the application will handle scaling:
  * Right click on the game's .exe file:
    - Properties -> Compatibility -> Change high DPI settings -> High DPI scaling override -> By application

#### Map zoom
The default 100% map scale makes the entire zone visible sized to the height or width constraint.
In zoom, the map draws all available data that fits within the rectangular viewport. The zoom
algorithm works to maximize the visible map closest to the player. Map edges will be pinned
to a viewport edge until the user moves at least half the viewport away, and then the map
background will scroll with the player centered in the viewport.

* Zeal options slider and default zoom select combobox
* Key bind: "Toggle Map Zoom" - toggles through 100%, 200%, 400%, 800% zoom
* Command examples:
  - `/map zoom 200` sets map scaling to 200% (2x)

#### Interactive mode
* Note: Use right click context menu in interactive mode to unlock the window to move and resize.

The map supports drag panning and mouse wheel zoom in interactive mode. Interactive mode is always 
enabled in external window mode, while a keybind toggle is used to toggle the internal overlay map
in and out of interactive mode. When not in interactive mode, the internal overlay map is transparent
to the mouse. When interactive mode is enabled, the map can be panned using a left mouse button drag
and zoomed using the scroll wheel. Once panning starts, auto-center is disabled until a right mouse
button click. The external window also supports a middle mouse button click to drop markers.

* Key bind: "Toggle Map Interactive Mode" - toggles internal overlay between transparent and interactive

#### Show zone mode and world data search
Zone maps other than the player's current location can be explored using the show_zone command. The
target zone is specified using the zone's short name (like /who all). Interactive mode, levels, grid,
labels, and poi search all work for the selected zone.

The world command allows browsing the available zone names in WorldData. See command examples below.

* Command examples
  - `/map show_zone gukbottom` shows the zone map for the Ruins of Old Guk
  - `/map show_zone` exits show_zone mode
  - `/map world dump` prints the zone ids, short names, and long names of all available zones
  - `/map world search karan` prints all available zones that contain 'karan' in their short or long names

#### Map grid
A simple background grid aligned at a selectable pitch is available. The x == 0 and y == 0 axes
are colored orange.

* Zeal options checkbox (enable) and slider (pitch)
* Command examples:
  - `/map grid` toggles grid on and off
  - `/map grid 500` sets the grid pitch to 500 loc units (lines at multiples of 500)

#### Map ring
A simple distance ring around the current position is available. The distance can be auto-set
based on the tracking skill for rangers, druids, and bards, so they can simply toggle the ring
on and off with `/map ring` (or explicitly on or off with `ring on` or `ring off`). The
`/map ring heading` command toggles on and off a setting to add a line from your position to
the ring radius in the direction of your heading. Up to four radius values can be provided,
to have multiple rings shown on the map at the same time. If you wish to mix radius numbers,
with the automatic track range, use the word `track` for the value. Radius values cannot go
below 10, or above 10000. Ring color settings are respective to the order in which the value
is entered, not from innermost to outtermost rings.

* Command examples:
  - `/map ring` if visible or a non-tracker, turns ring off
  - `/map ring` if not visible, sets the ring at max tracking distance per skill level
  - `/map ring on` sets the ring at max tracking distance per skill level
  - `/map ring off` turns ring off
  - `/map ring 500` sets the ring around the player at a distance of 500 (all classes)
  - `/map ring 250 track` sets the ring around the player at a distance of 250 AND sets another ring using tracking distance
  - `/map ring 100 200 300 400` sets four rings around the player at the distances of 100, 200, 300 and 400

#### Showing group and raid members
The map supports showing the live position of other group and raid members. The group
member markers are slighly shrunken player position markers and colored in this order
relative to their group listing: red, orange, green, blue, purple. The raid member
markers are simple fixed triangles with varying color.  Since there are a high number
of potential raid members, it is recommended to not use the persistent Show Raid checkbox
in the options tab and instead use the key bind to situationally toggle it on and off.

* Zeal options combobox to select group members mode (off, marker, numbers, names)
* Zeal checkbox to enable raid member visibility
* Zeal slider to adjust name length
* Key bind: "Toggle Map Show Raid" - Toggles visibility of raid members
* Key bind: "Flash Map Member Names" - Toggles (previously flashed) names of group and raid members
* Command examples:
  - `/map show_group` toggles the group member markers on and off
  - `/map show_group labels_off` disables group member labels
  - `/map show_group numbers` enables numeric (F2-F6) group member labels (uses nameplate colors)
  - `/map show_group names` enables shortened group member names (uses nameplate colors)
  - `/map show_group length 8` sets the shortened length of group and raid member names to 8
  - `/map show_raid` toggles the raid member markers on and off

#### Showing map levels
The map supports showing different levels based on the Brewall map color standards. Not all of
the zones are properly colored, but it does work well in some of the 3-D overlapping zones. It
also supports a simplified auto z-level mode that shows map data within a z-level range of the
player as fully opaque and further data at a faded alpha transparency level. The auto-mode
is selectable using the toggle map level keybinds (see below).

* Zeal slider to adjust the faded z-level alpha transparency value
* Key bind: "Toggle Map Level Up", "Toggle Map Level Down" - toggles up or down the visible level
  - The default index of 0 shows all levels and -1 = auto z-level.
* Command examples:
  - `/map level` shows the current zone's map data level info
  - `/map level 0` shows default of all levels
  - `/map level 2` shows the current zone's level 2 data
  - `/map level -1` enables auto z-level mode
  - `/map level autoz 10`  sets the auto z-level mode height limit to +/- 10 (setting to 0 restores default)

#### Position markers
The map supports adding position markers for easier identification of target coordinates. The
markers have a label centered above them, with the default set to the marker loc values. There
is no set limit to the number of markers. See how to clear them below.

* Zeal options slider to adjust the marker size
* The `/map loc` command will drop a marker at your current position
* Command examples:
  - `/map marker 1100 -500` adds a map marker at /loc of 1100, -500 labeled "(1100, -500)"
  - `/map 1100 -500` is a shortcut for the command above to set a marker at 1100, -500
  - `/map marker -300 200 camp` adds a map marker at /loc of -300, 200 labeled "camp"
  - `/map marker` clears all markers
  - `/map 0` is a shortcut for clearing all markers
  - `/map marker size 40` sets the marker size to "40%"

#### Adding line markers
The map supports adding orange line markers to identify paths or outline areas on the map. The
lines are specified in (y, x) pairs with up to 8 pairs per /map line command. Additional 
lines can be added (no hard limit) with more commands.

* Command examples:
  - `/map line 100 200 300 400` adds a line from (100,200) to (300, 400)
  - `/map line 1 2 3 4 5 6` adds lines from (1,2) to (3,4) and (3,4) to (5,6)
  - `/map line` clears all lines (auto-cleared on zoning)

#### Map font
The map supports selecting a "spritefont" formatted bitmap font file. A few sizes of arial
font are included with Zeal and are located in uifiles/zeal/fonts. See the zeal/bitmap_font.cpp
file for notes on how to generate new fonts. The default font is embedded in the code and can
be selected with the font name `default`.

* Zeal options combobox to select from available fonts
* Command examples:
  - `/map font arial_10` changes the current map font to Arial size 10

#### Map points of interest (poi), labels, and search
The map supports listing the available points of interest and adding them as labels to the map.
Note that some maps have many points of interest, so the all setting for the labels can clutter
up the map even in zoom. The keybind to toggle through the label modes is recommended.

* Zeal options combobox for setting the labels mode (off, summary, all)
* Key bind: "Toggle Map Labels" - toggles through the labels modes
* Command examples:
  - `/map poi` lists the available poi's, including their indices
  - `/map poi 4` adds a marker on index [4] of the `/map poi` list
  - `/map poi butcherblock` performs a text search of the poi list for butcherblock, reports 
     any matches, and adds a marker on the first one
  - `/map butcherblock` shortcut for above (does not work for terms that match other commands)
  - `/map labels summary` enables the summary labels (other options are `off`, `all`, or `marker`)

#### Map broadcast to rsay and gsay
The map supports broadcasting map marker and line commands to the rsay or gsay channels which
will trigger the zeal map on recipients to display those commands on their map. A message is
put in the target channel with a Zeal map trigger header followed by the command.

* Zeal options combobox to select from available fonts
* Command examples:
  - `/map rsay marker 1620 -240 Tunare` puts a marker for Tunare on raid members' maps
  - `/map gsay line 10 20 30 40` puts a line from (10,20) to (30,40) on group members' maps

#### Map data source
The map has simple support for external map data files. The map data_mode can be set to `internal`,
`both`, `external`, or `nointernalpoi`. In `both`, the internal maps are combined with any available
data from an external file for that zone. In `external`, the internal map data for the zone is ignored if
external map line data exists for that zone. In `nointernalpoi` it uses the internal map and loads in external
map data if it exists for that zone. In all cases internal data is used if external data is not present.

Note that some features, such as level recognition, are not currently supported with external data.

The external map files must be placed in a `map_files` directory in the root game directory
with zones named to match their short names (ie `map_files/commons.txt` contains the data for
West Commonlands). If that short name file is present, it will also look for an optional `_1.txt`
file (ie `map_files/commons_1.txt`) and parse it if present. Most Brewall map files with POIs can
be directly dropped in. Optional files are supported up to _10.txt (ie `map_files/commons_10.txt`).
The previous optional file must exist (ie: `map_files/commons_2.txt` must exist) before it will check
for the following one (ie: `map_files/commons_3.txt`)

The external map support requires a format compatible with Brewall map data.
```
L x0, y0, z0, x1, y1, z1, red, green, blue
P x, y, z, red, green, blue, ignored, label_string
```

* Zeal options combobox to set data mode
* Command examples:
  - `/map data_mode both` adds external zone map file data if present to internal maps
  - `/map data_mode external` uses external zone map files if present to replace internal maps
