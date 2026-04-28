/*
* SPDX-License-Identifier: GPL-2.0+
*
* ergo720                Copyright (c) 2023
* PatrickvL              Copyright (c) 2026
*
* This program is free software; you can redistribute it
* and/or modify it under the terms of the GNU General Public
* License as published by the Free Software Foundation; either
* version 2 of the License, or (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty
* of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software Foundation, Inc.,
* 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
*/

#include "zw.hpp"
#include "nt.hpp"
#include "obp.hpp"
#include "ps.hpp"


 // clang-format off
VOID XBOXAPI ZwContinue(PCONTEXT ContextRecord, BOOLEAN TestAlert)
{
	__asm {
		mov ecx, ContextRecord
		movzx edx, TestAlert
		int IDT_SERVICE_VECTOR_BASE + 8 // calls KiContinueService
	}
}

VOID XBOXAPI ZwRaiseException(PEXCEPTION_RECORD ExceptionRecord, PCONTEXT ContextRecord, BOOLEAN FirstChance)
{
	__asm {
		mov ecx, ExceptionRecord
		mov edx, ContextRecord
		movzx eax, FirstChance
		int IDT_SERVICE_VECTOR_BASE + 9 // calls KiRaiseExceptionService
	}
}
// clang-format on


EXPORTNUM(238) NTSTATUS XBOXAPI NtYieldExecution()
{
	// On Xbox with a single CPU, yield is essentially a no-op
	return STATUS_NO_YIELD_PERFORMED;
}

EXPORTNUM(224) NTSTATUS XBOXAPI NtResumeThread
(
	HANDLE ThreadHandle,
	PULONG PreviousSuspendCount
)
{
	PVOID ThreadObject;
	NTSTATUS Status = ObReferenceObjectByHandle(ThreadHandle, &PsThreadObjectType, &ThreadObject);

	if (NT_SUCCESS(Status)) {
		ULONG Count = KeResumeThread((PKTHREAD)ThreadObject);
		if (PreviousSuspendCount) {
			*PreviousSuspendCount = Count;
		}
		ObfDereferenceObject(ThreadObject);
	}

	return Status;
}

EXPORTNUM(228) NTSTATUS XBOXAPI NtSetSystemTime
(
	PLARGE_INTEGER SystemTime,
	PLARGE_INTEGER PreviousTime
)
{
	LARGE_INTEGER CurrentTime;
	KeQuerySystemTime(&CurrentTime);

	if (PreviousTime) {
		*PreviousTime = CurrentTime;
	}

	// Setting the system time is not supported in emulation
	return STATUS_SUCCESS;
}

EXPORTNUM(195) NTSTATUS XBOXAPI NtDeleteFile
(
	POBJECT_ATTRIBUTES ObjectAttributes
)
{
	HANDLE FileHandle;
	IO_STATUS_BLOCK IoStatusBlock;
	NTSTATUS Status = NtCreateFile(
		&FileHandle,
		DELETE,
		ObjectAttributes,
		&IoStatusBlock,
		nullptr,
		FILE_ATTRIBUTE_NORMAL,
		FILE_SHARE_DELETE,
		FILE_OPEN,
		FILE_DELETE_ON_CLOSE
	);

	if (NT_SUCCESS(Status)) {
		NtClose(FileHandle);
	}

	return Status;
}
