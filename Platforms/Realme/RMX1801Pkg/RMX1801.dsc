##
#  Copyright (c) 2011 - 2022, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2020, Intel Corporation. All rights reserved.
#  Copyright (c) 2018, Bingxing Wang. All rights reserved.
#  Copyright (c) Microsoft Corporation.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
##

################################################################################
#
# Defines Section - statements that will be processed to create a Makefile.
#
################################################################################
[Defines]
  PLATFORM_NAME                  = RMX1801
  PLATFORM_GUID                  = A89EEC5E-6B32-4D1C-9A6F-4BBDCBBDC7BF
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/RMX1801Pkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = RELEASE|DEBUG
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = RMX1801Pkg/RMX1801.fdf
  # 0 = SimpleFbDxe (reuse ABL's continuous-splash framebuffer @ 0x9D400000).
  # The OPPO DisplayDxe re-probes the panel, reads LCM ID 0x0 and powers the
  # panel off ("tps65132 init" -> black screen), so it must not be used.
  USE_CUSTOM_DISPLAY_DRIVER      = 0

!include StarlordPkg/StarlordPkg.dsc.inc

[PcdsFixedAtBuild]
  #
  # DDR Memory
  #
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x80000000

  #
  # UEFI Stack
  #
  gArmPlatformTokenSpaceGuid.PcdCPUCoresStackBase|0x9FF90000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x40000

  #
  # SMBIOS
  #
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Realme"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"Realme 2 Pro"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"RMX1801"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"RMX1801"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"18321"

  #
  # Simple Frame Buffer
  #
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferWidth|1080
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferHeight|2340
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferColorDepth|32

  #
  # Platform PEI
  #
  gQcomPkgTokenSpaceGuid.PcdPlatformType|"LA"

[LibraryClasses]
  #
  # Memory Libraries
  #
  MemoryMapLib|RMX1801Pkg/Library/MemoryMapLib/MemoryMapLib.inf

  #
  # QCOM Libraries
  #
  ConfigurationMapLib|RMX1801Pkg/Library/ConfigurationMapLib/ConfigurationMapLib.inf

!if $(TARGET) == DEBUG
  #
  # Debug Serial (UART + FrameBuffer)
  #
  SerialPortLib|RMX1801Pkg/Library/UartFrameBufferSerialPortLib/UartFrameBufferSerialPortLib.inf
!endif

[Components]
  #
  # ACPI Tables
  #
  RMX1801/AcpiTables.inf

  #
  # Platform Drivers
  #
  RMX1801Pkg/Drivers/TscResConfigDxe/TscResConfigDxe.inf
