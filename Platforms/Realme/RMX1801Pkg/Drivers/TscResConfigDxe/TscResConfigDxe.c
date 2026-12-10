#include <Library/DebugLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>

#include <Protocol/EFIClock.h>

#include "EFITlmm.h"

STATIC EFI_GUID mQcomTlmmProtocolGuid = QCOM_TLMM_PROTOCOL_GUID;

STATIC
EFI_STATUS
EnableClockByName (
  IN  EFI_CLOCK_PROTOCOL  *ClockProtocol,
  IN  CONST CHAR8         *ClockName,
  OUT UINTN               *OutClockId OPTIONAL
  )
{
  EFI_STATUS  Status;
  BOOLEAN     IsEnabled = FALSE;
  UINTN       ClockId   = 0;

  Status = ClockProtocol->GetClockID (ClockProtocol, ClockName, &ClockId);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "TscResConfig: GetClockID(%a) failed: %r\n", ClockName, Status));
    return Status;
  }

  Status = ClockProtocol->IsClockEnabled (ClockProtocol, ClockId, &IsEnabled);
  if (!EFI_ERROR (Status) && !IsEnabled) {
    Status = ClockProtocol->EnableClock (ClockProtocol, ClockId);
    if (EFI_ERROR (Status)) {
      DEBUG ((EFI_D_ERROR, "TscResConfig: EnableClock(%a) failed: %r\n", ClockName, Status));
      return Status;
    }
  }

  if (OutClockId != NULL) {
    *OutClockId = ClockId;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
TscResConfigEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS              Status;
  EFI_CLOCK_PROTOCOL      *ClockProtocol = NULL;
  EFI_QCOM_TLMM_PROTOCOL  *TlmmProtocol  = NULL;
  UINTN                   SpiClkId       = 0;
  UINT32                  ResultFreq     = 0;
  UINT32                  ResetPinCfg;
  UINT32                  IrqPinCfg;

  /* Enable BLSP1 AHB and QUP4 SPI app clocks (Windows SDM660 lacks PEP0) */
  Status = gBS->LocateProtocol (&gEfiClockProtocolGuid, NULL, (VOID **)&ClockProtocol);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "TscResConfig: LocateProtocol(Clock) failed: %r\n", Status));
    return Status;
  }

  Status = EnableClockByName (ClockProtocol, "gcc_blsp1_ahb_clk", NULL);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  /* Configure SPI4 frequency (9.6 MHz) before enabling QUP4 SPI clock */
  Status = ClockProtocol->GetClockID (ClockProtocol, "gcc_blsp1_qup4_spi_apps_clk", &SpiClkId);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "TscResConfig: GetClockID(qup4_spi) failed: %r\n", Status));
    return Status;
  }

  Status = ClockProtocol->SetClockFreqHz (
                            ClockProtocol,
                            SpiClkId,
                            9600000,
                            EFI_CLOCK_FREQUENCY_HZ_CLOSEST,
                            &ResultFreq
                            );
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "TscResConfig: SetClockFreqHz(9.6 MHz) failed: %r\n", Status));
  } else {
    DEBUG ((EFI_D_INFO, "TscResConfig: BLSP1 QUP4 SPI clock = %u Hz\n", ResultFreq));
  }

  Status = EnableClockByName (ClockProtocol, "gcc_blsp1_qup4_spi_apps_clk", NULL);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  /* Configure TLMM pins for BLSP1 SPI4 (GPIO 12..15, func=1, 6mA) + Touch INT/RST */
  Status = gBS->LocateProtocol (&mQcomTlmmProtocolGuid, NULL, (VOID **)&TlmmProtocol);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "TscResConfig: LocateProtocol(TLMM) failed: %r\n", Status));
    return Status;
  }

  /* GPIO 12: MOSI, GPIO 13: MISO, GPIO 14: CS_N, GPIO 15: CLK (blsp_spi4 = func 1) */
  TlmmProtocol->ConfigGpio (EFI_GPIO_CFG (12, 1, GPIO_OUTPUT, GPIO_NO_PULL, GPIO_6MA), TLMM_GPIO_ENABLE);
  TlmmProtocol->ConfigGpio (EFI_GPIO_CFG (13, 1, GPIO_INPUT,  GPIO_NO_PULL, GPIO_6MA), TLMM_GPIO_ENABLE);
  TlmmProtocol->ConfigGpio (EFI_GPIO_CFG (14, 1, GPIO_OUTPUT, GPIO_NO_PULL, GPIO_6MA), TLMM_GPIO_ENABLE);
  TlmmProtocol->ConfigGpio (EFI_GPIO_CFG (15, 1, GPIO_OUTPUT, GPIO_NO_PULL, GPIO_6MA), TLMM_GPIO_ENABLE);

  /* GPIO 67: Touch IRQ input with internal pull-up */
  IrqPinCfg = EFI_GPIO_CFG (67, 0, GPIO_INPUT, GPIO_PULL_UP, GPIO_2MA);
  TlmmProtocol->ConfigGpio (IrqPinCfg, TLMM_GPIO_ENABLE);

  /* GPIO 66: Touch RESET output; issue a clean reset pulse and leave deasserted HIGH */
  ResetPinCfg = EFI_GPIO_CFG (66, 0, GPIO_OUTPUT, GPIO_NO_PULL, GPIO_2MA);
  TlmmProtocol->ConfigGpio (ResetPinCfg, TLMM_GPIO_ENABLE);
  TlmmProtocol->GpioOut (ResetPinCfg, GPIO_LOW_VALUE);
  MicroSecondDelay (5000);
  TlmmProtocol->GpioOut (ResetPinCfg, GPIO_HIGH_VALUE);
  MicroSecondDelay (15000);

  return EFI_SUCCESS;
}
