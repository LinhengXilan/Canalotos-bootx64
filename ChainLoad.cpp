/**
 * @file ChainLoad.cpp
 * @author LinhengXilan
 * @version 0.0.0.1
 * @date 2026-12-15
 */

#include <ChainLoad.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/DevicePath.h>
#include <Protocol/LoadedImage.h>

namespace
{
	constexpr UINT8 kEndType = 0x7F;
	constexpr UINT8 kEndSubType = 0xFF;
	constexpr UINTN kEndSize = 4;

	constexpr UINT8 kMediaType = 0x04;
	constexpr UINT8 kFilePathSub = 0x04;

	/* 文件路径设备路径节点（库里的 DevicePath.h 没有定义它） */
#pragma pack(1)
	struct FilePathDevicePath
	{
		EFI_DEVICE_PATH_PROTOCOL Header;
		CHAR16                   PathName[1];
	};
#pragma pack()

	UINTN DevicePathSize(const EFI_DEVICE_PATH_PROTOCOL* devicePath)
	{
		const UINT8* begin = reinterpret_cast<const UINT8*>(devicePath);
		const UINT8* p = begin;

		for (;;)
		{
			const EFI_DEVICE_PATH_PROTOCOL* node =
				reinterpret_cast<const EFI_DEVICE_PATH_PROTOCOL*>(p);

			UINTN len = static_cast<UINTN>(node->Length[0]) | (static_cast<UINTN>(node->Length[1]) << 8);
			if (len < sizeof(EFI_DEVICE_PATH_PROTOCOL))
			{
				return 0;   // 损坏，避免死循环
			}

			p += len;
			if (node->Type == kEndType && node->SubType == kEndSubType)
			{
				break;
			}
		}

		return static_cast<UINTN>(p - begin);
	}

	EFI_DEVICE_PATH_PROTOCOL* BuildFilePathDevicePath(
		const EFI_DEVICE_PATH_PROTOCOL* volumePath,
		const CHAR16* filePath)
	{
		if (volumePath == NULL || filePath == NULL)
		{
			return NULL;
		}

		UINTN volumeSize = DevicePathSize(volumePath);
		if (volumeSize <= kEndSize)
		{
			return NULL;
		}
		UINTN volumeBody = volumeSize - kEndSize;   // 去掉原 End 节点

		UINTN chars = 0;
		while (filePath[chars] != 0)
		{
			chars++;
		}

		UINT16 nodeLen = static_cast<UINT16>(kEndSize + (chars + 1) * sizeof(CHAR16));

		UINT8* buffer = static_cast<UINT8*>(
			AllocatePool(volumeBody + nodeLen + kEndSize));
		if (buffer == NULL)
		{
			return NULL;
		}

		gBS->CopyMem(buffer, const_cast<EFI_DEVICE_PATH_PROTOCOL*>(volumePath), volumeBody);

		/* 文件路径节点 */
		EFI_DEVICE_PATH_PROTOCOL* node =
			reinterpret_cast<EFI_DEVICE_PATH_PROTOCOL*>(buffer + volumeBody);
		node->Type = kMediaType;
		node->SubType = kFilePathSub;
		node->Length[0] = static_cast<UINT8>(nodeLen & 0xFF);
		node->Length[1] = static_cast<UINT8>(nodeLen >> 8);

		CHAR16* name = reinterpret_cast<CHAR16*>(buffer + volumeBody + sizeof(EFI_DEVICE_PATH_PROTOCOL));
		gBS->CopyMem(name, const_cast<CHAR16*>(filePath), (chars + 1) * sizeof(CHAR16));

		/* 结尾节点 */
		EFI_DEVICE_PATH_PROTOCOL* end =
			reinterpret_cast<EFI_DEVICE_PATH_PROTOCOL*>(buffer + volumeBody + nodeLen);
		end->Type = kEndType;
		end->SubType = kEndSubType;
		end->Length[0] = static_cast<UINT8>(kEndSize);
		end->Length[1] = 0;

		return reinterpret_cast<EFI_DEVICE_PATH_PROTOCOL*>(buffer);
	}
}

EFI_STATUS ChainLoadEfi(IN EFI_HANDLE imageHandle, IN const CHAR16* filePath)
{
	if (imageHandle == NULL || filePath == NULL)
	{
		return EFI_INVALID_PARAMETER;
	}

	EFI_LOADED_IMAGE_PROTOCOL* loadedImage = NULL;
	EFI_STATUS status = gBS->OpenProtocol(imageHandle, &gEfiLoadedImageProtocolGuid,
		reinterpret_cast<VOID**>(&loadedImage), imageHandle, NULL,
		EFI_OPEN_PROTOCOL_GET_PROTOCOL);
	if (EFI_ERROR(status))
	{
		return status;
	}
	if (loadedImage == NULL || loadedImage->DeviceHandle == NULL)
	{
		return EFI_NOT_FOUND;
	}

	/* 当前卷的设备路径（不含文件名） */
	EFI_DEVICE_PATH_PROTOCOL* volumePath = NULL;
	status = gBS->OpenProtocol(loadedImage->DeviceHandle, &gEfiDevicePathProtocolGuid,
		reinterpret_cast<VOID**>(&volumePath), imageHandle, NULL,
		EFI_OPEN_PROTOCOL_GET_PROTOCOL);
	if (EFI_ERROR(status))
	{
		return status;
	}

	EFI_DEVICE_PATH_PROTOCOL* fileDevicePath = BuildFilePathDevicePath(volumePath, filePath);
	if (fileDevicePath == NULL)
	{
		return EFI_OUT_OF_RESOURCES;
	}

	EFI_HANDLE childHandle = NULL;
	status = gBS->LoadImage(TRUE, imageHandle, fileDevicePath, NULL, 0, &childHandle);
	FreePool(fileDevicePath);
	if (EFI_ERROR(status))
	{
		return status;
	}

	UINTN  exitDataSize = 0;
	CHAR16* exitData = NULL;
	status = gBS->StartImage(childHandle, &exitDataSize, &exitData);

	if (exitData != NULL)
	{
		FreePool(exitData);
	}
	gBS->UnloadImage(childHandle);

	return status;
}