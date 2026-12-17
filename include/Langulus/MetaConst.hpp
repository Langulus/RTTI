///                                                                           
/// Langulus::RTTI                                                            
/// Copyright (c) 2012 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: MIT                                              
///                                                                           
#pragma once
#include "MetaData.hpp"
#include "RTTI/DefinitionConst.hpp"


namespace Langulus::RTTI
{
   namespace Inner
   {
   #if LANGULUS_FEATURE(MANAGED_REFLECTION)
      ///                                                                     
      /// Relies on the definition limits to pack an ID into the smallest     
      /// possible space, but also uses some additional bits to encode some   
      /// often used information about the definition. The handle still has   
      /// to be transformed into a pointer for more advanced uses, but in     
      /// general it is likely to avoid an indirection altogether at the      
      /// cost of a bitwise operation, making it a bit more cache-friendly,   
      /// and worth experimenting with                                        
      #pragma pack(push, 1)
      struct MetaConstPacked_16 : MetaPacked<2> {
         using CTTI_Abstract = No;
         using CTTI_Named    = Yes<"CMeta">;

         using Base = MetaPacked;

         constexpr MetaConstPacked_16() noexcept = default;
         constexpr MetaConstPacked_16(MetaConstPacked_16 const&) noexcept = default;
         constexpr MetaConstPacked_16(MetaConstPacked_16&&) noexcept = default;
         constexpr MetaConstPacked_16(nullptr_t) noexcept;
         constexpr MetaConstPacked_16(Inner::Definition const*) noexcept;
         constexpr MetaConstPacked_16(DefinitionConst const*) noexcept;

         constexpr MetaConstPacked_16& operator = (MetaConstPacked_16 const&) noexcept = default;
         constexpr MetaConstPacked_16& operator = (MetaConstPacked_16&&) noexcept = default;
         constexpr MetaConstPacked_16& operator = (nullptr_t) noexcept;
         constexpr MetaConstPacked_16& operator = (DefinitionConst const*) noexcept;

         constexpr bool operator == (const MetaConstPacked_16&) const noexcept;

         constexpr explicit operator Inner::Definition const* () const noexcept {
            return static_cast<Inner::Definition const*>(GetDefinition());
         }

         auto GetName()          const noexcept -> Token;
         auto GetInfo()          const noexcept -> Token;
         auto GetCppName()       const noexcept -> Token;
         auto GetHash()          const noexcept -> Hash;
         auto GetVersionMajor()  const noexcept -> unsigned;
         auto GetVersionMinor()  const noexcept -> unsigned;
         auto GetBoundaries()    const noexcept -> Definition::BoundarySet const&;
         auto GetDefinition()    const noexcept -> DefinitionConst const*;

         IF_SAFE(explicit operator bool() const noexcept);

         auto GetType()   const noexcept -> DMeta;
         auto GetFiller() const noexcept -> DefinitionConst::FFiller;
      };
      #pragma pack(pop)
      
      static_assert(sizeof(MetaConstPacked_16) == 2);
   #endif

      /// A naked pointer to a definition. Probably the fastest, but most     
      /// memory-inefficient on 64bit systems                                 
      struct MetaConstNaked : MetaNaked<DefinitionConst> {
         using CTTI_Abstract = No;
         using CTTI_Named    = Yes<"CMeta">;

         using MetaNaked::MetaNaked;
         using MetaNaked::operator =;
         using MetaNaked::operator bool;

         auto GetType() const noexcept -> DMeta {
            return mDefinition ? mDefinition->mType : DMeta{};
         }
         auto GetFiller() const noexcept -> DefinitionConst::FFiller {
            return mDefinition ? mDefinition->mFillConstant : nullptr;
         }
      };
   }
}

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
   #include "RTTI/MetaConstStructured.inl"
#endif

#if LANGULUS_FEATURE(LOGGING)
namespace fmt
{
   ///                                                                        
   /// Extend FMT to be capable of logging constant types                     
   #if LANGULUS_FEATURE(MANAGED_REFLECTION)
   template<>
   struct formatter<::Langulus::RTTI::Inner::MetaConstPacked_16> {
      using M = ::Langulus::RTTI::Inner::MetaConstPacked_16;

      template<class CONTEXT>
      constexpr auto parse(CONTEXT& ctx) {return ctx.begin();}

      template<class CONTEXT>
      auto format(M const& c, CONTEXT& ctx) const {
         return format_to(ctx.out(), "{}", c.GetName());
      }
   };
   #endif
   
   template<>
   struct formatter<::Langulus::RTTI::Inner::MetaConstNaked> {
      using M = ::Langulus::RTTI::Inner::MetaConstNaked;

      template<class CONTEXT>
      constexpr auto parse(CONTEXT& ctx) {return ctx.begin();}

      template<class CONTEXT>
      auto format(M const& c, CONTEXT& ctx) const {
         return format_to(ctx.out(), "{}", c.GetName());
      }
   };
}
#endif

#include "RTTI/DefinitionConst.inl"

namespace Langulus
{
   using RTTI::CMeta;

   /// Constant definition retrieval                                          
   ///   @tparam E constant to get definition from                            
   ///   @return the definition                                               
   template<auto E>
   CMeta MetaConstOf() {
      using T = decltype(E);
      using CONSTANTS = NamedValuesOf<T>;
      if constexpr (not CT::Void<CONSTANTS>) {
         // Reflecting named values                                     
         auto result = ForEachConstOr(CONSTANTS{}, []<class C>{
            if constexpr (C::Constant == E)
               return RTTI::DefinitionConst::Reflect<T, C>();
            else
               return No {};
         });
         if constexpr (CT::Supported<decltype(result)>)
            return result;
         else
            return {};
      }
      return {};
   }
}