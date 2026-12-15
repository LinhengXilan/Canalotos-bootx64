/**
 * @file UefiMain.cpp
 * @author LinhengXilan
 * @version 0.0.0.1
 * @date 2026-12-14
 */

#include <Library/UefiApplicationEntryPoint.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <ChainLoad.h>

constexpr CHAR16 kClosloadPath[] = L"\\EFI\\Canalotos\\closload.efi";

EFI_STATUS EFIAPI UefiMain(EFI_HANDLE imageHandle, EFI_SYSTEM_TABLE* systemTable)
{
    EFI_STATUS status = EFI_SUCCESS;
    Print(L"bootx64: loading %s\n", kClosloadPath);

	status = ChainLoadEfi(imageHandle, kClosloadPath);
    if (EFI_ERROR(status))
    {
        Print(L"bootx64: ChainLoadEfi failed: %r\n", status);
        while (true) {}
    }

    Print(L"bootx64: child returned\n");

    while (true)
    {

    }
    return status;
}

VOID EFIAPI ProcessLibraryConstructorList(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE* SystemTable)
{
    EFI_STATUS Status = UefiBootServicesTableLibConstructor(ImageHandle, SystemTable);
    ASSERT_EFI_ERROR(Status);

    // Status = UefiRuntimeServicesTableLibConstructor(ImageHandle, SystemTable);
    // ASSERT_EFI_ERROR(Status);
}

EFI_STATUS EFIAPI ProcessModuleEntryPointList(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE* SystemTable)
{
    return UefiMain(ImageHandle, SystemTable);
}

VOID EFIAPI ProcessLibraryDestructorList(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE* SystemTable)
{

}