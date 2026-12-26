app "Settings" 660 460

tab = 0
msg = ""
wifi_nets = []
bt_devs = []
users = []
tick = 99

command refresh()
  wifi_nets = wifi_list()
  bt_devs = bt_list()
  users = users_list()
  tick = 0
end

command has_user(nm)
  for hu in users
    if hu == nm then
      return true
    end
  end
  return false
end

command try_add(nm)
  if has_user(nm) then
    return false
  end
  if adduser(nm) then
    msg = "Added user " + nm + " with folder /home/" + nm
    refresh()
    return true
  end
  return false
end

refresh()

every frame
  tick += 1
  if tick > 20 then
    refresh()
  end
  clear(rgb(13, 19, 36))
  rect(0, 0, 660, 44, rgb(24, 36, 64))
  label(16, 14, "Settings", 16, rgb(236, 242, 255))
  for i from 0 to 3
    tx = 16 + i * 122
    tc = rgb(22, 34, 60)
    if i == tab then
      tc = rgb(84, 76, 220)
    end
    roundrect(tx, 54, 114, 34, 9, tc)
    if i == 0 then
      label(tx + 32, 63, "Wi-Fi", 16, rgb(236, 242, 255))
    else if i == 1 then
      label(tx + 16, 63, "Bluetooth", 16, rgb(236, 242, 255))
    else if i == 2 then
      label(tx + 36, 63, "Users", 16, rgb(236, 242, 255))
    else
      label(tx + 36, 63, "About", 16, rgb(236, 242, 255))
    end
  end
  if tab == 0 then
    if wifi_on() then
      roundrect(24, 104, 130, 32, 8, rgb(30, 140, 100))
      label(42, 112, "Wi-Fi: ON", 16, rgb(240, 255, 248))
    else
      roundrect(24, 104, 130, 32, 8, rgb(60, 76, 110))
      label(38, 112, "Wi-Fi: OFF", 16, rgb(220, 228, 244))
    end
    cur = wifi_current()
    if cur == "" then
      label(174, 112, "Not connected", 16, rgb(160, 176, 208))
    else
      label(174, 112, "Connected to " + cur, 16, rgb(130, 235, 180))
    end
    if wifi_on() then
      for i from 0 to len(wifi_nets) - 1
        nm = item(wifi_nets, i)
        y = 160 + i * 36
        roundrect(24, y, 420, 30, 8, rgb(24, 38, 68))
        label(38, y + 7, nm, 16, rgb(228, 236, 252))
        if nm == cur then
          label(360, y + 7, "connected", 16, rgb(130, 235, 180))
        end
      end
      label(24, 410, "Wi-Fi probe cores only: no firmware, no connection. Real networking uses Ethernet.", 16, rgb(140, 160, 200))
    else
      label(24, 160, "Type wifi in the terminal for the Wi-Fi card probe status.", 16, rgb(140, 160, 200))
    end
  else if tab == 1 then
    if bt_on() then
      roundrect(24, 104, 140, 32, 8, rgb(30, 120, 170))
      label(38, 112, "Bluetooth: ON", 16, rgb(240, 250, 255))
    else
      roundrect(24, 104, 140, 32, 8, rgb(60, 76, 110))
      label(36, 112, "Bluetooth: OFF", 16, rgb(220, 228, 244))
    end
    if bt_on() then
      for i from 0 to len(bt_devs) - 1
        nm = item(bt_devs, i)
        y = 160 + i * 36
        roundrect(24, y, 420, 30, 8, rgb(24, 38, 68))
        label(38, y + 7, nm, 16, rgb(228, 236, 252))
        if bt_paired(nm) then
          label(330, y + 7, "paired", 16, rgb(130, 235, 180))
        else
          label(310, y + 7, "pair >", 16, rgb(150, 190, 250))
        end
      end
      label(24, 410, "ROS 1.0.0 can detect a USB Bluetooth adapter. Type bluetooth in the terminal.", 16, rgb(140, 160, 200))
    else
      label(24, 160, "Bluetooth pairing is not available in ROS 1.0.0.", 16, rgb(140, 160, 200))
    end
  else if tab == 2 then
    cu = currentuser()
    label(24, 104, "Signed in as " + cu, 16, rgb(130, 235, 180))
    for i from 0 to len(users) - 1
      nm = item(users, i)
      y = 140 + i * 34
      roundrect(24, y, 380, 28, 8, rgb(24, 38, 68))
      label(38, y + 6, nm, 16, rgb(228, 236, 252))
      if nm == cu then
        label(320, y + 6, "current", 16, rgb(130, 235, 180))
      else
        label(308, y + 6, "switch >", 16, rgb(150, 190, 250))
      end
    end
    roundrect(24, 380, 160, 32, 8, rgb(84, 76, 220))
    label(38, 388, "Add demo user", 16, rgb(240, 242, 255))
    label(200, 388, "Click a user to switch.", 16, rgb(140, 160, 200))
  else
    label(28, 112, "ROS (RealOS) 1.0.0", 32, rgb(240, 245, 255))
    label(28, 162, "Kernel: 32-bit x86 C code. Own boot loader. No Linux.", 16, rgb(214, 224, 244))
    label(28, 192, "RealScript: native 2D/3D engine (.rs apps and games).", 16, rgb(214, 224, 244))
    label(28, 222, "Python: native subset interpreter (not full Python).", 16, rgb(214, 224, 244))
    label(28, 252, "Network: real Ethernet with DHCP. Wi-Fi probe cores only (no firmware).", 16, rgb(250, 200, 120))
    label(28, 282, "Browser: local HTML pages and real http:// web pages.", 16, rgb(250, 200, 120))
    label(28, 312, "Desktop: windows, taskbar, start menu, 8 app windows.", 16, rgb(214, 224, 244))
    label(28, 342, "Disks: IDE PIO and AHCI SATA. CD: live mode. Disk: installed mode.", 16, rgb(214, 224, 244))
  end
  rect(0, 432, 660, 28, rgb(18, 28, 52))
  if msg != "" then
    label(12, 438, msg, 16, rgb(150, 230, 170))
  else
    label(12, 438, "Settings: network, Bluetooth, users and system info", 16, rgb(140, 160, 200))
  end
  if clicked() then
    mx = mousex()
    my = mousey()
    if my >= 54 and my < 88 then
      for i from 0 to 3
        if mx >= 16 + i * 122 and mx < 130 + i * 122 then
          tab = i
          msg = ""
        end
      end
    else if my >= 104 and my < 136 then
      if tab == 0 and mx >= 24 and mx < 154 then
        wifi_set(not wifi_on())
        if wifi_on() then
          msg = "Wi-Fi probe only: no firmware or connection."
        else
          msg = "Wi-Fi turned off."
        end
        refresh()
      else if tab == 1 and mx >= 24 and mx < 164 then
        bt_set(not bt_on())
        if bt_on() then
          msg = "Bluetooth pairing is not supported in ROS 1.0.0."
        else
          msg = "Bluetooth turned off."
        end
        refresh()
      end
    else if tab == 2 and my >= 380 and my < 412 and mx >= 24 and mx < 184 then
      added = false
      for c in ["guest", "alex", "sam"]
        if not added then
          if try_add(c) then
            added = true
          end
        end
      end
      if not added then
        msg = "The demo users guest, alex and sam already exist."
      end
    else if tab == 0 and wifi_on() and my >= 160 and my < 404 then
      row = floor((my - 160) / 36)
      if row >= 0 and row < len(wifi_nets) and mx >= 24 and mx < 444 then
        nm = item(wifi_nets, row)
        wifi_connect(nm)
        msg = "Wi-Fi probe only: no firmware or connection."
        refresh()
      end
    else if tab == 1 and bt_on() and my >= 160 and my < 404 then
      row = floor((my - 160) / 36)
      if row >= 0 and row < len(bt_devs) and mx >= 24 and mx < 444 then
        nm = item(bt_devs, row)
        if bt_paired(nm) then
          msg = nm + " is already paired."
        else
          bt_pair(nm)
          msg = "Paired with " + nm + " (simulated radio)."
        end
      end
    else if tab == 2 and my >= 140 and my < 412 then
      row = floor((my - 140) / 34)
      if row >= 0 and row < len(users) and mx >= 24 and mx < 404 then
        nm = item(users, row)
        su(nm)
        msg = "Signed in as " + nm + ". Home folder: /home/" + nm
        refresh()
      end
    end
  end
end
