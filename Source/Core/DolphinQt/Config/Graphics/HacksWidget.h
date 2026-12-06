// Copyright 2017 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QWidget>

class ConfigBool;
class GraphicsPane;
class QString;

namespace Config
{
class Layer;
}  // namespace Config

class HacksWidget final : public QWidget
{
  Q_OBJECT
public:
  explicit HacksWidget(GraphicsPane* gfx_pane);

private:
  void CreateWidgets();
  void ConnectWidgets();
  void AddDescriptions();

  void UpdateBoundingBoxEnabled(const QString& backend_name);
  void UpdateSkipPresentingDuplicateFramesEnabled();

  void OnBackendChanged(const QString& backend_name);

  // EFB
  ConfigBool* m_skip_efb_cpu;

  // External Framebuffer
  ConfigBool* m_immediate_xfb;
  ConfigBool* m_skip_duplicate_xfbs;

  // Other
  ConfigBool* m_disable_bounding_box;
  ConfigBool* m_vi_skip;

  Config::Layer* m_game_layer = nullptr;
};
