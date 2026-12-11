// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef UNIXNU_BOOT_SPLASH_H
#define UNIXNU_BOOT_SPLASH_H

#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/GraphicsOutput.h>

#if __has_include ("Gta4lBootLogoData.h")
#include "Gta4lBootLogoData.h"

STATIC_ASSERT (
  (GTA4L_LOGO_WIDTH > 0) && (GTA4L_LOGO_HEIGHT > 0) &&
  ((UINTN)GTA4L_LOGO_WIDTH * (UINTN)GTA4L_LOGO_HEIGHT == sizeof (mGta4lLogoAlpha)),
  "Gta4lBootLogoData.h mask size mismatch"
  );

STATIC
UINT8
LogoChannel (UINT8 Background, UINT8 Alpha)
{
  return Background + ((255 - Background) * Alpha + 127) / 255;
}
#endif

STATIC
BOOLEAN
UniXNUShowBootSplash (VOID)
{
#if __has_include ("Gta4lBootLogoData.h")
  EFI_GRAPHICS_OUTPUT_PROTOCOL  *Gop;
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL Background = { GTA4L_LOGO_BLUE, GTA4L_LOGO_GREEN, GTA4L_LOGO_RED, 0 };
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL *Logo;
  EFI_STATUS                   Status;
  UINTN                        Width;
  UINTN                        Height;
  UINTN                        Index;

  Gop = NULL;
  Status = EFI_NOT_FOUND;
  if ((gST != NULL) && (gST->ConsoleOutHandle != NULL)) {
    Status = gBS->HandleProtocol (gST->ConsoleOutHandle, &gEfiGraphicsOutputProtocolGuid, (VOID **)&Gop);
  }
  if (EFI_ERROR (Status) || (Gop == NULL)) {
    Status = gBS->LocateProtocol (&gEfiGraphicsOutputProtocolGuid, NULL, (VOID **)&Gop);
  }
  if (EFI_ERROR (Status) || (Gop == NULL) || (Gop->Mode == NULL) || (Gop->Mode->Info == NULL)) {
    return FALSE;
  }
  Width = Gop->Mode->Info->HorizontalResolution;
  Height = Gop->Mode->Info->VerticalResolution;
  if ((Width < GTA4L_LOGO_WIDTH) || (Height < GTA4L_LOGO_HEIGHT)) {
    return FALSE;
  }
  Logo = AllocatePool (sizeof (*Logo) * sizeof (mGta4lLogoAlpha));
  if (Logo == NULL) {
    return FALSE;
  }
  for (Index = 0; Index < sizeof (mGta4lLogoAlpha); Index++) {
    UINT8 Alpha = mGta4lLogoAlpha[Index];
    Logo[Index].Blue = LogoChannel (Background.Blue, Alpha);
    Logo[Index].Green = LogoChannel (Background.Green, Alpha);
    Logo[Index].Red = LogoChannel (Background.Red, Alpha);
    Logo[Index].Reserved = 0;
  }
  Status = Gop->Blt (Gop, &Background, EfiBltVideoFill, 0, 0, 0, 0, Width, Height, 0);
  if (!EFI_ERROR (Status)) {
    Status = Gop->Blt (Gop, Logo, EfiBltBufferToVideo, 0, 0,
                       (Width - GTA4L_LOGO_WIDTH) / 2, (Height - GTA4L_LOGO_HEIGHT) / 2,
                       GTA4L_LOGO_WIDTH, GTA4L_LOGO_HEIGHT, 0);
  }
  FreePool (Logo);
  return !EFI_ERROR (Status);
#else
  return FALSE;
#endif
}

#endif
