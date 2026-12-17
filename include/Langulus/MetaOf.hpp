///                                                                           
/// Langulus::RTTI                                                            
/// Copyright (c) 2012 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: MIT                                              
///                                                                           
#pragma once
#include "MetaData.hpp"
#include "MetaTag.hpp"
#include "MetaConst.hpp"
#include "MetaVerb.hpp"


namespace Langulus
{
   /// Get the meta definition of a type, deducing whether it's a data, verb, 
   /// or tag. Note: anything can be data, so meta-data is given only if      
   /// not evaluated to be a tag or verb, which might not be desired. Use one 
   /// of the alternatives above to explicitly state your intent.             
   ///   @tparam T type to get meta definition of                             
   ///   @return the meta definition of the provided type                     
   template<class T>
   auto MetaOf() {
      using DT = Decay<T>;
      if constexpr (CT::DefineTag<DT>)
         return MetaTagOf<DT>();
      else if constexpr (CT::DefineVerb<DT>)
         return MetaVerbOf<DT>();
      else
         return MetaDataOf<T>();
   }

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
   /// Convenience literals for getting meta definitions from token...        
   LANGULUS(INLINED)
   DMeta operator ""_dmeta(const char* token, size_t size) noexcept {
      return RTTI::Registry::GetMetaDataByToken(Token {token, size});
   }

   LANGULUS(INLINED)
   TMeta operator ""_tmeta(const char* token, size_t size) noexcept {
      return RTTI::Registry::GetMetaTagByToken(Token {token, size});
   }

   LANGULUS(INLINED)
   CMeta operator ""_cmeta(const char* token, size_t size) noexcept {
      return RTTI::Registry::GetMetaConstByToken(Token {token, size});
   }

   LANGULUS(INLINED)
   VMeta operator ""_vmeta(const char* token, size_t size) noexcept {
      return RTTI::Registry::GetMetaVerbByToken(Token {token, size});
   }
   
   /// ... as well as getting them manually                                   
   LANGULUS(INLINED)
   DMeta MetaDataOf(Token const& token) noexcept {
      return RTTI::Registry::GetMetaDataByToken(token);
   }

   LANGULUS(INLINED)
   TMeta MetaTagOf(Token const& token) noexcept {
      return RTTI::Registry::GetMetaTagByToken(token);
   }

   LANGULUS(INLINED)
   VMeta MetaVerbOf(Token const& token) noexcept {
      return RTTI::Registry::GetMetaVerbByToken(token);
   }

   LANGULUS(INLINED)
   CMeta MetaConstOf(Token const& token) noexcept {
      return RTTI::Registry::GetMetaConstByToken(token);
   }
#endif
}
