/**
 * @file Include/ChainLoad.h
 * @author LinhengXilan
 * @version 0.0.0.1
 * @date 2026-12-15
 */

#ifndef CHAINLOAD_H
#define CHAINLOAD_H

#include <Uefi.h>

/**
 * @brief 从当前卷加载并启动另一个 EFI 应用程序。
 *
 * @param [in] imageHandle 本映像的句柄。
 * @param [in] filePath    卷内绝对路径，例如 L"\\Canalotos\\closload.efi"。
 *
 * @retval EFI_SUCCESS           子映像已启动并返回成功。
 * @retval EFI_INVALID_PARAMETER 参数为空。
 * @retval EFI_NOT_FOUND         找不到当前卷。
 */
EFI_STATUS ChainLoadEfi(IN EFI_HANDLE imageHandle, IN const CHAR16* filePath);

#endif
