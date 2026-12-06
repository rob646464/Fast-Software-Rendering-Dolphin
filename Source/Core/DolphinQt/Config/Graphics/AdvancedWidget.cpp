// Copyright 2017 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "DolphinQt/Config/Graphics/AdvancedWidget.h"

#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QVBoxLayout>

#include "Core/Config/GraphicsSettings.h"
#include "Core/Config/SYSCONFSettings.h"
#include "Core/ConfigManager.h"
#include "Core/Core.h"
#include "Core/System.h"

#include "DolphinQt/Config/ConfigControls/ConfigBool.h"
#include "DolphinQt/Config/ConfigControls/ConfigChoice.h"
#include "DolphinQt/Config/ConfigControls/ConfigInteger.h"
#include "DolphinQt/Config/GameConfigWidget.h"
#include "DolphinQt/Config/Graphics/GraphicsPane.h"
#include "DolphinQt/Settings.h"

AdvancedWidget::AdvancedWidget(GraphicsPane* gfx_pane) : m_game_layer{gfx_pane->GetConfigLayer()}
{
  CreateWidgets();
  ConnectWidgets();
  AddDescriptions();

  connect(&Settings::Instance(), &Settings::EmulationStateChanged, this, [this](Core::State state) {
    OnEmulationStateChanged(state != Core::State::Uninitialized);
  });

  OnEmulationStateChanged(!Core::IsUninitialized(Core::System::GetInstance()));
}

void AdvancedWidget::CreateWidgets()
{
  const bool local_edit = m_game_layer != nullptr;

  auto* main_layout = new QVBoxLayout;

  // Debugging
  auto* debugging_box = new QGroupBox(tr("Debugging"));
  auto* debugging_layout = new QGridLayout();
  debugging_box->setLayout(debugging_layout);

  m_log_render_time = new ConfigBool(tr("Log Render Time to File"),
                                     Config::GFX_LOG_RENDER_TIME_TO_FILE, m_game_layer);

  debugging_layout->addWidget(m_log_render_time, 0, 0);

  // Utility
  auto* utility_box = new QGroupBox(tr("Utility"));
  auto* utility_layout = new QGridLayout();
  utility_box->setLayout(utility_layout);

  m_dump_xfb_target = new ConfigBool(tr("Dump XFB Target"), Config::GFX_DUMP_XFB_TARGET);

  if (local_edit)
  {
    // It's hazardous to accidentally set these in a game ini.
    m_dump_xfb_target->setEnabled(false);
  }

  m_enable_graphics_mods =
      new ConfigBool(tr("Enable Graphics Mods"), Config::GFX_MODS_ENABLE, m_game_layer);

  utility_layout->addWidget(m_enable_graphics_mods, 0, 0);
  utility_layout->addWidget(m_dump_xfb_target, 0, 1);

  // Texture dumping
  auto* texture_dump_box = new QGroupBox(tr("Texture Dumping"));
  auto* texture_dump_layout = new QGridLayout();
  texture_dump_box->setLayout(texture_dump_layout);
  m_dump_textures = new ConfigBool(tr("Enable"), Config::GFX_DUMP_TEXTURES);
  m_dump_base_textures = new ConfigBool(tr("Dump Base Textures"), Config::GFX_DUMP_BASE_TEXTURES);
  m_dump_mip_textures = new ConfigBool(tr("Dump Mip Maps"), Config::GFX_DUMP_MIP_TEXTURES);
  m_dump_mip_textures->setEnabled(m_dump_textures->isChecked());
  m_dump_base_textures->setEnabled(m_dump_textures->isChecked());

  if (local_edit)
  {
    // It's hazardous to accidentally set dumping in a game ini.
    m_dump_textures->setEnabled(false);
    m_dump_base_textures->setEnabled(false);
    m_dump_mip_textures->setEnabled(false);
  }

  texture_dump_layout->addWidget(m_dump_textures, 0, 0);

  texture_dump_layout->addWidget(m_dump_base_textures, 1, 0);
  texture_dump_layout->addWidget(m_dump_mip_textures, 1, 1);

  // Frame dumping
  auto* dump_box = new QGroupBox(tr("Frame Dumping"));
  auto* dump_layout = new QGridLayout();
  dump_box->setLayout(dump_layout);

  m_frame_dumps_resolution_type =
      new ConfigChoice({tr("Window Resolution"), tr("Aspect Ratio Corrected Internal Resolution"),
                        tr("Raw Internal Resolution")},
                       Config::GFX_FRAME_DUMPS_RESOLUTION_TYPE, m_game_layer);
  m_png_compression_level =
      new ConfigInteger(0, 9, Config::GFX_PNG_COMPRESSION_LEVEL, m_game_layer);
  dump_layout->addWidget(new QLabel(tr("Resolution Type:")), 0, 0);
  dump_layout->addWidget(m_frame_dumps_resolution_type, 0, 1);

#if defined(HAVE_FFMPEG)
  m_dump_use_lossless =
      new ConfigBool(tr("Use Lossless Codec (Ut Video)"), Config::GFX_USE_LOSSLESS, m_game_layer);

  m_dump_bitrate = new ConfigInteger(0, 1000000, Config::GFX_BITRATE_KBPS, m_game_layer, 1000);
  m_dump_bitrate->setEnabled(!m_dump_use_lossless->isChecked());

  dump_layout->addWidget(m_dump_use_lossless, 1, 0);
  dump_layout->addWidget(new QLabel(tr("Bitrate (kbps):")), 2, 0);
  dump_layout->addWidget(m_dump_bitrate, 2, 1);
#endif

  dump_layout->addWidget(new QLabel(tr("PNG Compression Level:")), 3, 0);
  m_png_compression_level->SetTitle(tr("PNG Compression Level"));
  dump_layout->addWidget(m_png_compression_level, 3, 1);

  // Crop.
  auto* crop_box = new QGroupBox(tr("Crop"));
  auto* crop_box_layout = new QVBoxLayout();
  crop_box->setLayout(crop_box_layout);

  m_crop_to_aspect_ratio =
      new ConfigBool(tr("To Aspect Ratio"), Config::GFX_CROP_TO_ASPECT_RATIO, m_game_layer);
  m_crop_custom = new ConfigBool(tr("Custom"), Config::GFX_CROP_CUSTOM, m_game_layer);

  m_crop_custom_box = new QGroupBox(tr("Custom"));
  auto* misc_crop_custom_layout = new QGridLayout();
  m_crop_custom_box->setLayout(misc_crop_custom_layout);
  m_crop_custom_box->setDisabled(!m_crop_custom->isChecked());

  m_crop_custom_left = new ConfigInteger(0, 640, Config::GFX_CROP_CUSTOM_LEFT, m_game_layer, 1);
  auto crop_custom_left_label = new ConfigIntegerLabel(tr("Left"), m_crop_custom_left);
  m_crop_custom_top = new ConfigInteger(0, 528, Config::GFX_CROP_CUSTOM_TOP, m_game_layer, 1);
  auto crop_custom_top_label = new ConfigIntegerLabel(tr("Top"), m_crop_custom_top);
  m_crop_custom_right = new ConfigInteger(0, 640, Config::GFX_CROP_CUSTOM_RIGHT, m_game_layer, 1);
  auto crop_custom_right_label = new ConfigIntegerLabel(tr("Right"), m_crop_custom_right);
  m_crop_custom_bottom = new ConfigInteger(0, 528, Config::GFX_CROP_CUSTOM_BOTTOM, m_game_layer, 1);
  auto crop_custom_bottom_label = new ConfigIntegerLabel(tr("Bottom"), m_crop_custom_bottom);

  misc_crop_custom_layout->addWidget(crop_custom_left_label, 0, 0);
  misc_crop_custom_layout->addWidget(m_crop_custom_left, 0, 1);
  misc_crop_custom_layout->addWidget(crop_custom_top_label, 0, 2);
  misc_crop_custom_layout->addWidget(m_crop_custom_top, 0, 3);
  misc_crop_custom_layout->addWidget(crop_custom_right_label, 1, 0);
  misc_crop_custom_layout->addWidget(m_crop_custom_right, 1, 1);
  misc_crop_custom_layout->addWidget(crop_custom_bottom_label, 1, 2);
  misc_crop_custom_layout->addWidget(m_crop_custom_bottom, 1, 3);

  crop_box_layout->addWidget(m_crop_to_aspect_ratio);
  crop_box_layout->addWidget(m_crop_custom);
  crop_box_layout->addWidget(m_crop_custom_box);

  // Misc.
  auto* misc_box = new QGroupBox(tr("Misc"));
  auto* misc_layout = new QGridLayout();
  misc_box->setLayout(misc_layout);

  m_enable_prog_scan =
      new ConfigBool(tr("Enable Progressive Scan"), Config::SYSCONF_PROGRESSIVE_SCAN, m_game_layer);
  m_sw_rasterizer_threads =
      new ConfigInteger(0, 64, Config::GFX_SW_RASTERIZER_THREADS, m_game_layer);

  misc_layout->addWidget(m_enable_prog_scan, 0, 0, 1, -1);
  misc_layout->addWidget(new QLabel(tr("Software Renderer Threads:")), 1, 0);
  misc_layout->addWidget(m_sw_rasterizer_threads, 1, 1);

  main_layout->addWidget(debugging_box);
  main_layout->addWidget(utility_box);
  main_layout->addWidget(texture_dump_box);
  main_layout->addWidget(dump_box);
  main_layout->addWidget(crop_box);
  main_layout->addWidget(misc_box);
  main_layout->addStretch();

  setLayout(main_layout);
}

void AdvancedWidget::ConnectWidgets()
{
  connect(m_dump_textures, &QCheckBox::toggled, this, [this](bool checked) {
    m_dump_mip_textures->setEnabled(checked);
    m_dump_base_textures->setEnabled(checked);
  });
  connect(m_enable_graphics_mods, &QCheckBox::toggled, this,
          [](bool checked) { emit Settings::Instance().EnableGfxModsChanged(checked); });
  connect(m_crop_custom, &QCheckBox::toggled, this,
          [this](bool checked) { m_crop_custom_box->setDisabled(!checked); });
#if defined(HAVE_FFMPEG)
  connect(m_dump_use_lossless, &QCheckBox::toggled, this,
          [this](bool checked) { m_dump_bitrate->setEnabled(!checked); });
#endif
}

void AdvancedWidget::OnEmulationStateChanged(bool running)
{
  m_enable_prog_scan->setEnabled(!running);
}

void AdvancedWidget::AddDescriptions()
{
  static const char TR_LOG_RENDERTIME_DESCRIPTION[] = QT_TR_NOOP(
      "Logs the render time of every frame to User/Logs/render_time.txt.<br><br>Use this "
      "feature to measure Dolphin's performance.<br><br><dolphin_emphasis>If "
      "unsure, leave this unchecked.</dolphin_emphasis>");
  static const char TR_DUMP_TEXTURE_DESCRIPTION[] =
      QT_TR_NOOP("Dumps decoded game textures based on the other flags to "
                 "User/Dump/Textures/&lt;game_id&gt;/.<br><br><dolphin_emphasis>If unsure, leave "
                 "this unchecked.</dolphin_emphasis>");
  static const char TR_DUMP_MIP_TEXTURE_DESCRIPTION[] = QT_TR_NOOP(
      "Whether to dump mipmapped game textures to "
      "User/Dump/Textures/&lt;game_id&gt;/.<br><br>"
      "<dolphin_emphasis>If unsure, leave this checked.</dolphin_emphasis>");
  static const char TR_DUMP_BASE_TEXTURE_DESCRIPTION[] = QT_TR_NOOP(
      "Whether to dump base game textures to "
      "User/Dump/Textures/&lt;game_id&gt;/.<br><br><dolphin_emphasis>If unsure, leave "
      "this checked.</dolphin_emphasis>");
  static const char TR_DUMP_XFB_DESCRIPTION[] =
      QT_TR_NOOP("Dumps the contents of XFB copies to User/Dump/Textures/.<br><br>"
                 "<dolphin_emphasis>If unsure, leave this unchecked.</dolphin_emphasis>");
  static const char TR_LOAD_GRAPHICS_MODS_DESCRIPTION[] =
      QT_TR_NOOP("Loads graphics mods from User/Load/GraphicsMods/.<br><br><dolphin_emphasis>If "
                 "unsure, leave this unchecked.</dolphin_emphasis>");
  static const char TR_FRAME_DUMPS_RESOLUTION_TYPE_DESCRIPTION[] = QT_TR_NOOP(
      "Selects how frame dumps (videos) and screenshots are going to be captured.<br>If the game "
      "or window resolution change during a recording, multiple video files might be created.<br>"
      "Note that color correction and cropping are always ignored by the captures."
      "<br><br><b>Window Resolution</b>: Uses the output window resolution (without black bars)."
      "<br>This is a simple dumping option that will capture the image more or less as you see it."
      "<br><b>Aspect Ratio Corrected Internal Resolution</b>: "
      "Uses the Internal Resolution (XFB size), and corrects it by the target aspect ratio.<br>"
      "This option will consistently dump at the specified Internal Resolution "
      "regardless of how the image is displayed during recording."
      "<br><b>Raw Internal Resolution</b>: Uses the Internal Resolution (XFB size) "
      "without correcting it with the target aspect ratio.<br>"
      "This will provide a clean dump without any aspect ratio correction so users have as raw as "
      "possible input for external editing software.<br><br><dolphin_emphasis>If unsure, leave "
      "this at \"Aspect Ratio Corrected Internal Resolution\".</dolphin_emphasis>");
#if defined(HAVE_FFMPEG)
  static const char TR_USE_LOSSLESS_DESCRIPTION[] =
      QT_TR_NOOP("Encodes frame dumps using the Ut Video codec. If this option is unchecked, a "
                 "lossy Xvid codec will be used.<br><br><dolphin_emphasis>If "
                 "unsure, leave this unchecked.</dolphin_emphasis>");
#endif
  static const char TR_PNG_COMPRESSION_LEVEL_DESCRIPTION[] =
      QT_TR_NOOP("Specifies the zlib compression level to use when saving PNG images (both for "
                 "screenshots and framedumping).<br><br>"
                 "Since PNG uses lossless compression, this does not affect the image quality; "
                 "instead, it is a trade-off between file size and compression time.<br><br>"
                 "A value of 0 uses no compression at all.  A value of 1 uses very little "
                 "compression, while the maximum value of 9 applies a lot of compression.  "
                 "However, for PNG files, levels between 3 and 6 are generally about as good as "
                 "level 9 but finish in significantly less time.<br><br>"
                 "<dolphin_emphasis>If unsure, leave this at 6.</dolphin_emphasis>");
  static const char TR_PROGRESSIVE_SCAN_DESCRIPTION[] = QT_TR_NOOP(
      "Enables progressive scan if supported by the emulated software. Most games don't have "
      "any issue with this.<br><br><dolphin_emphasis>If unsure, leave this "
      "unchecked.</dolphin_emphasis>");
  static const char TR_SW_RASTERIZER_THREADS_DESCRIPTION[] =
      QT_TR_NOOP("Number of threads that draw pixels. 0 uses one per physical CPU core.");

  // Crop.
  static const char TR_CROP_TO_ASPECT_RATIO_DESCRIPTION[] = QT_TR_NOOP(
      "Crops the picture from its native aspect ratio (which rarely exactly matches 4:3 or 16:9, "
      "because it often includes overscan) to the specific user target aspect ratio (e.g. 4:3 or "
      "16:9)."
      "<br><br>This option was previously known as Graphics/Advanced/Misc/Crop."
      "<br><br><dolphin_emphasis>If unsure, leave this unchecked.</dolphin_emphasis>");
  static const char TR_CROP_CUSTOM_DESCRIPTION[] = QT_TR_NOOP(
      "Enables options to crop the picture by discrete native pixels (independent of the internal "
      "resolution setting) in order to attain a specific "
      "user target aspect ratio. Useful to resolve letterboxing issues."
      " <br><br><dolphin_emphasis>If unsure, leave this unchecked.</dolphin_emphasis>");
  static const char TR_CROP_CUSTOM_LEFT[] = QT_TR_NOOP(
      "Crops the picture left side by discrete native pixels (independent of the internal "
      "resolution setting) in order to attain a specific user target aspect ratio. "
      " <br><br><dolphin_emphasis>If unsure, leave this value to 0.</dolphin_emphasis>");
  static const char TR_CROP_CUSTOM_TOP[] = QT_TR_NOOP(
      "Crops the picture top side by discrete native pixels (independent of the internal "
      "resolution setting) in order to attain a specific user target aspect ratio. "
      " <br><br><dolphin_emphasis>If unsure, leave this value to 0.</dolphin_emphasis>");
  static const char TR_CROP_CUSTOM_RIGHT[] = QT_TR_NOOP(
      "Crops the picture right side by discrete native pixels (independent of the internal "
      "resolution setting) in order to attain a specific user target aspect ratio. "
      " <br><br><dolphin_emphasis>If unsure, leave this value to 0.</dolphin_emphasis>");
  static const char TR_CROP_CUSTOM_BOTTOM[] = QT_TR_NOOP(
      "Crops the picture bottom side by discrete native pixels (independent of the internal "
      "resolution setting) in order to attain a specific user target aspect ratio. "
      " <br><br><dolphin_emphasis>If unsure, leave this value to 0.</dolphin_emphasis>");

  m_log_render_time->SetDescription(tr(TR_LOG_RENDERTIME_DESCRIPTION));
  m_dump_textures->SetDescription(tr(TR_DUMP_TEXTURE_DESCRIPTION));
  m_dump_mip_textures->SetDescription(tr(TR_DUMP_MIP_TEXTURE_DESCRIPTION));
  m_dump_base_textures->SetDescription(tr(TR_DUMP_BASE_TEXTURE_DESCRIPTION));
  m_dump_xfb_target->SetDescription(tr(TR_DUMP_XFB_DESCRIPTION));
  m_enable_graphics_mods->SetDescription(tr(TR_LOAD_GRAPHICS_MODS_DESCRIPTION));
  m_frame_dumps_resolution_type->SetDescription(tr(TR_FRAME_DUMPS_RESOLUTION_TYPE_DESCRIPTION));
#ifdef HAVE_FFMPEG
  m_dump_use_lossless->SetDescription(tr(TR_USE_LOSSLESS_DESCRIPTION));
#endif
  m_png_compression_level->SetDescription(tr(TR_PNG_COMPRESSION_LEVEL_DESCRIPTION));
  m_enable_prog_scan->SetDescription(tr(TR_PROGRESSIVE_SCAN_DESCRIPTION));
  m_sw_rasterizer_threads->SetTitle(tr("Software Renderer Threads"));
  m_sw_rasterizer_threads->SetDescription(tr(TR_SW_RASTERIZER_THREADS_DESCRIPTION));
  m_crop_to_aspect_ratio->SetDescription(tr(TR_CROP_TO_ASPECT_RATIO_DESCRIPTION));
  m_crop_custom->SetDescription(tr(TR_CROP_CUSTOM_DESCRIPTION));
  m_crop_custom_left->SetDescription(tr(TR_CROP_CUSTOM_LEFT));
  m_crop_custom_top->SetDescription(tr(TR_CROP_CUSTOM_TOP));
  m_crop_custom_right->SetDescription(tr(TR_CROP_CUSTOM_RIGHT));
  m_crop_custom_bottom->SetDescription(tr(TR_CROP_CUSTOM_BOTTOM));
}
