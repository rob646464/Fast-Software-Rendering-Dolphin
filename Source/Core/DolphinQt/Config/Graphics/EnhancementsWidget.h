// Copyright 2017 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QWidget>

class ConfigBool;
class ConfigChoice;
class ConfigStringChoice;
class GraphicsPane;
class QPushButton;
class ToolTipPushButton;

namespace Config
{
class Layer;
}  // namespace Config

class EnhancementsWidget final : public QWidget
{
  Q_OBJECT
public:
  explicit EnhancementsWidget(GraphicsPane* gfx_pane);

private:
  void CreateWidgets();
  void ConnectWidgets();
  void AddDescriptions();

  void OnBackendChanged();
  void LoadPostProcessingShaders();
  void ShaderChanged();

  void ConfigureColorCorrection();
  void ConfigurePostProcessingShader();

  // Enhancements
  ConfigChoice* m_output_resampling_combo;
  ConfigStringChoice* m_post_processing_effect;
  ToolTipPushButton* m_configure_color_correction;
  QPushButton* m_configure_post_processing_effect;
  ConfigBool* m_disable_copy_filter;

  Config::Layer* m_game_layer = nullptr;
};
