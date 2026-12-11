#pragma once
#include <Windows.h>
#include "../Exceptions/Exceptions.hpp"
#include "../Logs/Logs.hpp"
#include "../Graphics/Graphics.hpp"

namespace Utils
{
	void Cleanup();
	void QuickCleanup();
	__declspec(noreturn) void QuickExit();

	template <typename Signature>
	struct Delegate;

	template <typename Ret, typename... Args>
	struct Delegate<Ret(Args...)>
	{
		using FnPtr = Ret (*)(void*, Args...);

		void* instance = nullptr;
		FnPtr fn = nullptr;

		inline void Invoke(Args... args) const
		{
			if (fn)
			{
				fn(instance, args...);
			}
		}

		template <auto MemberFn, typename T>
		static Delegate Bind(T* obj)
		{
			return {
				obj,
				[](void* ptr, Args... args) -> Ret {
					return (static_cast<T*>(ptr)->*MemberFn)(args...);
				}
			};
		}
	};
}