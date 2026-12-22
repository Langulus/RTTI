///                                                                           
/// Langulus::RTTI                                                            
/// Copyright (c) 2012 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: MIT                                              
///                                                                           
#include <Langulus/Testing/CommonTypes.hpp>
#include <Langulus/MetaOf.hpp>

#if LANGULUS_FEATURE(LOGGING) and not defined(LANGULUS_LOGGER_DISABLE_ERRORS)
   #include <Langulus/Logger.hpp>
#endif

namespace doctest
{
   template<>
   struct StringMaker<::Langulus::RTTI::DMeta> {
      static String convert(::Langulus::RTTI::DMeta const& value) {
         return toString(static_cast<::std::string>(value.GetName()));
      }
   };
}

namespace ResolveTestA::Shared { struct Item {}; }
namespace ResolveTestB::Shared { struct Item {}; }
namespace ResolveTestA::Other { struct Unique {}; }
namespace ResolveExact { struct Item {}; }
namespace ResolveTestA::ResolveExact { struct Item {}; }
namespace N1 { struct TestCreate {}; }

namespace ExactMatchTests {
   struct Component { using CTTI_DefineTag = NamedTag<"ExactComponent">; };
   struct Key { using CTTI_DefineTag = NamedTag<"Keyboard::ExactComponent">; };
   struct ClashTag { using CTTI_DefineTag = NamedTag<"ExactClash">; };
   struct ClashData { using CTTI_Named = Yes<"ExactClash">; };
   struct QualifiedClash { using CTTI_DefineTag = NamedTag<"Keyboard::ExactClash">; };
   struct Datum { using CTTI_Named = Yes<"ExactDatum">; };
   struct QualifiedDatum { using CTTI_DefineTag = NamedTag<"Keyboard::ExactDatum">; };
   struct FirstPartial { using CTTI_DefineTag = NamedTag<"First::NoExact">; };
   struct SecondPartial { using CTTI_DefineTag = NamedTag<"Second::NoExact">; };
   struct QualifiedPositiveOperator { using CTTI_DefineTag = NamedTag<"Math::+~+">; };
   struct QualifiedNegativeOperator { using CTTI_DefineTag = NamedTag<"Math::-~-">; };
   struct TestDestroy {};
   struct NumberButNamedByCTTI {};
}

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
enum ConstantCollisionValue {
   CollisionCheckFirst = 104729,
   CollisionCheckSecond = 104723,
   CollisionCheckThird = 104717
};

struct ConstantCollisionOwner {
   int mValue;
   ConstantCollisionOwner(ConstantCollisionValue value) : mValue {value} {}
   using CTTI_Values = Types<
      NamedValue<CollisionCheckThird, "CollisionCheck::OwnerFirst">,
      NamedValue<CollisionCheckThird, "CollisionCheck::OwnerAlias">
   >;
};

#if LANGULUS_FEATURE(LOGGING) and not defined(LANGULUS_LOGGER_DISABLE_ERRORS)
struct ConstantCollisionLog final : Logger::Interface {
   mutable std::string mText;
   ConstantCollisionLog() { Logger::AttachRedirector(this); }
   ~ConstantCollisionLog() { Logger::DettachRedirector(this); }
   void Write(std::string_view const& text) const noexcept override { mText += text; }
   void Write(Logger::Style) const noexcept override {}
   void NewLine() const noexcept override {}
   void Clear() const noexcept override {}
   auto GetFilename() const noexcept -> std::string_view override { return {}; }
};
#endif

TEST_CASE("Conflicting names for the same constant are reported") {
   using First = NamedValue<CollisionCheckFirst, "CollisionCheck::First">;
   using SameName = NamedValue<CollisionCheckFirst, "collisioncheck::FIRST">;
   using Alias = NamedValue<CollisionCheckFirst, "CollisionCheck::Alias">;
   using Automatic = NamedValue<CollisionCheckSecond>;
   using AutomaticAlias = NamedValue<CollisionCheckSecond, "CollisionCheck::AutomaticAlias">;

   const auto first = RTTI::DefinitionConst::Reflect<int, First>();
   REQUIRE(first);
   REQUIRE((RTTI::DefinitionConst::Reflect<long long, SameName>() == first));
   REQUIRE_THROWS_AS((RTTI::DefinitionConst::Reflect<int, Alias>()), RTTI::MetaException);
   REQUIRE_THROWS_AS((RTTI::DefinitionConst::Reflect<long long, Alias>()), RTTI::MetaException);
   REQUIRE(RTTI::Registry::GetMetaConstByToken("CollisionCheck::First") == first);
   REQUIRE_FALSE(RTTI::Registry::GetMetaConstByToken("CollisionCheck::Alias"));

   const auto automatic = RTTI::DefinitionConst::Reflect<int, Automatic>();
   REQUIRE(automatic);
   REQUIRE((RTTI::DefinitionConst::Reflect<int, Automatic>() == automatic));
   REQUIRE_THROWS_AS((RTTI::DefinitionConst::Reflect<int, AutomaticAlias>()), RTTI::MetaException);
}

TEST_CASE("Constant collisions are reported during data reflection") {
   #if LANGULUS_FEATURE(LOGGING) and not defined(LANGULUS_LOGGER_DISABLE_ERRORS)
      ConstantCollisionLog log;
      REQUIRE(MetaDataOf<ConstantCollisionOwner>());
      REQUIRE(RTTI::Registry::GetMetaConstByToken("CollisionCheck::OwnerFirst"));
      REQUIRE_FALSE(RTTI::Registry::GetMetaConstByToken("CollisionCheck::OwnerAlias"));
      INFO(log.mText);
      REQUIRE(log.mText.find("Constant value conflict") != std::string::npos);
      REQUIRE(log.mText.find("CollisionCheck::OwnerFirst") != std::string::npos);
      REQUIRE(log.mText.find("CollisionCheck::OwnerAlias") != std::string::npos);
   #else
      REQUIRE_THROWS_AS(MetaDataOf<ConstantCollisionOwner>(), RTTI::MetaException);
   #endif
}

TEST_CASE("Exact names take precedence over namespaced matches") {
   const auto component = MetaTagOf<ExactMatchTests::Component>();
   (void) MetaTagOf<ExactMatchTests::Key>();

   REQUIRE(RTTI::Registry::DisambiguateMeta("exactcomponent") == component.GetDefinition());
   REQUIRE(RTTI::Registry::DisambiguateMeta("EXACTCOMPONENT") == component.GetDefinition());

   const auto create = MetaVerbOf<Verbs::TestCreate>();
   (void) MetaDataOf<N1::TestCreate>();
   (void) MetaDataOf<ExactMatchTests::TestDestroy>();
   REQUIRE(RTTI::Registry::DisambiguateMeta("testcreate") == create.GetDefinition());
   REQUIRE(RTTI::Registry::DisambiguateMeta("testdestroy") == create.GetDefinition());
   (void) MetaTagOf<ExactMatchTests::QualifiedPositiveOperator>();
   (void) MetaTagOf<ExactMatchTests::QualifiedNegativeOperator>();
   REQUIRE(RTTI::Registry::DisambiguateMeta("+~+") == create.GetDefinition());
   REQUIRE(RTTI::Registry::DisambiguateMeta("-~-") == create.GetDefinition());

   const auto number = MetaConstOf<::NumberButNamed>();
   (void) MetaDataOf<ExactMatchTests::NumberButNamedByCTTI>();
   REQUIRE(RTTI::Registry::DisambiguateMeta("NumberButNamedByCTTI") == number.GetDefinition());

   const auto datum = MetaDataOf<ExactMatchTests::Datum>();
   (void) MetaTagOf<ExactMatchTests::QualifiedDatum>();
   REQUIRE(RTTI::Registry::DisambiguateMeta("exactdatum") == datum.GetDefinition());

   const auto data = MetaDataOf<ExactMatchTests::ClashData>();
   const auto tag = MetaTagOf<ExactMatchTests::ClashTag>();
   (void) MetaTagOf<ExactMatchTests::QualifiedClash>();
   REQUIRE(RTTI::Registry::DisambiguateMeta("ExactClash") == data.GetDefinition());
   REQUIRE(RTTI::Registry::DisambiguateMeta("exactclash") == tag.GetDefinition());

   (void) MetaTagOf<ExactMatchTests::FirstPartial>();
   (void) MetaTagOf<ExactMatchTests::SecondPartial>();
   REQUIRE_THROWS(RTTI::Registry::DisambiguateMeta("noexact"));
}
#endif

SCENARIO("Comparing different meta types with one another") {
   GIVEN("Reflected types") {
      const auto dmeta = MetaDataOf<Complex>();
      REQUIRE(dmeta);
      const auto not_abstract_dmeta = dmeta.GetDefinition();
      const RTTI::Inner::Definition* a_dmeta = not_abstract_dmeta;
      REQUIRE(not_abstract_dmeta);
      REQUIRE(dmeta == not_abstract_dmeta);

      const auto vmeta = MetaVerbOf<Verbs::TestCreate>();
      REQUIRE(vmeta);
      const auto not_abstract_vmeta = vmeta.GetDefinition();
      const RTTI::Inner::Definition* a_vmeta = not_abstract_vmeta;
      REQUIRE(not_abstract_vmeta);
      REQUIRE(vmeta == not_abstract_vmeta);

      const auto tmeta = MetaTagOf<Tags::TestName>();
      REQUIRE(tmeta);
      const auto not_abstract_tmeta = tmeta.GetDefinition();
      const RTTI::Inner::Definition* a_tmeta = not_abstract_tmeta;
      REQUIRE(not_abstract_tmeta);
      REQUIRE(tmeta == not_abstract_tmeta);

      const auto cmeta = MetaConstOf<::Number>();
      REQUIRE(cmeta);
      const auto not_abstract_cmeta = cmeta.GetDefinition();
      const RTTI::Inner::Definition* a_cmeta = not_abstract_cmeta;
      REQUIRE(not_abstract_cmeta);
      REQUIRE(cmeta == not_abstract_cmeta);

      static_assert(not Exact<decltype(not_abstract_dmeta), decltype(not_abstract_vmeta), decltype(not_abstract_tmeta), decltype(not_abstract_cmeta)>);

      static_assert(not CT::ComparableEqual<DMeta, TMeta>);
      static_assert(not CT::ComparableEqual<DMeta, CMeta>);
      static_assert(not CT::ComparableEqual<DMeta, VMeta>);
      static_assert(not CT::ComparableEqual<TMeta, VMeta>);
      static_assert(not CT::ComparableEqual<TMeta, CMeta>);

      static_assert(    CT::ComparableEqual<DMeta, decltype(a_dmeta)>);
      static_assert(    CT::ComparableEqual<DMeta, decltype(a_vmeta)>);
      static_assert(    CT::ComparableEqual<DMeta, decltype(a_tmeta)>);
      static_assert(    CT::ComparableEqual<DMeta, decltype(a_cmeta)>);

      static_assert(    CT::ComparableEqual<TMeta, decltype(a_dmeta)>);
      static_assert(    CT::ComparableEqual<TMeta, decltype(a_vmeta)>);
      static_assert(    CT::ComparableEqual<TMeta, decltype(a_tmeta)>);
      static_assert(    CT::ComparableEqual<TMeta, decltype(a_cmeta)>);

      static_assert(    CT::ComparableEqual<CMeta, decltype(a_dmeta)>);
      static_assert(    CT::ComparableEqual<CMeta, decltype(a_vmeta)>);
      static_assert(    CT::ComparableEqual<CMeta, decltype(a_tmeta)>);
      static_assert(    CT::ComparableEqual<CMeta, decltype(a_cmeta)>);

      static_assert(    CT::ComparableEqual<VMeta, decltype(a_dmeta)>);
      static_assert(    CT::ComparableEqual<VMeta, decltype(a_vmeta)>);
      static_assert(    CT::ComparableEqual<VMeta, decltype(a_tmeta)>);
      static_assert(    CT::ComparableEqual<VMeta, decltype(a_cmeta)>);

      REQUIRE(a_dmeta != a_vmeta);
      REQUIRE(a_dmeta != a_tmeta);
      REQUIRE(a_vmeta != a_tmeta);
   }
}

#if LANGULUS_FEATURE(MANAGED_REFLECTION)
SCENARIO("Testing ambiguous symbols") {
   GIVEN("Reflected types with similar names in different namespaces") {
      const auto n0t = MetaDataOf<EmptyType>();
      const auto n1t = MetaDataOf<N1::EmptyType>();
      const auto n1c = MetaDataOf<N1::TestCreate>();
      const auto n2t = MetaDataOf<N2::EmptyType>();
      const auto n3t = MetaDataOf<N3::emptytype>();
      const auto vvv = MetaVerbOf<Verbs::TestCreate>();
      const auto complexMeta = MetaDataOf<ImplicitlyReflectedDataWithTraits>();
      (void) MetaDataOf<AnotherTypeWithSimilarilyNamedValues>();

      WHEN("Meta is retrieved by exact token, that is not case-sensitive") {
         REQUIRE(n0t == RTTI::Registry::GetMetaDataByToken("EmptyType"));
         REQUIRE(n1t == RTTI::Registry::GetMetaDataByToken("N1::EmptyType"));
         REQUIRE(n1c == RTTI::Registry::GetMetaDataByToken("N1::TestCreate"));
         REQUIRE(n2t == RTTI::Registry::GetMetaDataByToken("N2::EmptyType"));
         REQUIRE(n3t == RTTI::Registry::GetMetaDataByToken("N3::EmptyType"));

         REQUIRE(n0t == RTTI::Registry::GetMetaDataByToken("emptytype"));
         REQUIRE(n1t == RTTI::Registry::GetMetaDataByToken("N1::emptytype"));
         REQUIRE(n2t == RTTI::Registry::GetMetaDataByToken("N2::emptytype"));
         REQUIRE(n3t == RTTI::Registry::GetMetaDataByToken("N3::emptytype"));
         REQUIRE(n1t == RTTI::Registry::GetMetaDataByToken("n1::emptytype"));
         REQUIRE(n2t == RTTI::Registry::GetMetaDataByToken("n2::emptytype"));
         REQUIRE(n3t == RTTI::Registry::GetMetaDataByToken("n3::emptytype"));

         REQUIRE(complexMeta == RTTI::Registry::GetMetaDataByToken("MyType"));
         REQUIRE(nullptr == RTTI::Registry::GetMetaDataByToken("TestCreate"));
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("TestCreate"));
         REQUIRE(nullptr == RTTI::Registry::GetMetaVerbByToken("N1::EmptyType"));
      }

      WHEN("Meta is retrieved by ambiguous token, that is not case-sensitive") {
         auto found0 = RTTI::Registry::GetAmbiguousMeta("emptytype");
         auto found1 = RTTI::Registry::GetAmbiguousMeta("::emptytype");
         auto found2 = RTTI::Registry::GetAmbiguousMeta("testcreate");
         auto found3 = RTTI::Registry::GetAmbiguousMeta("one");
         auto found4 = RTTI::Registry::GetAmbiguousMeta("two");
         auto found5 = RTTI::Registry::GetAmbiguousMeta("three");
         auto found6 = RTTI::Registry::GetAmbiguousMeta("MyType");

         REQUIRE(found0.size() == 4);
         REQUIRE(found0.find(n0t.GetDefinition()) != found0.end());
         REQUIRE(found0.find(n1t.GetDefinition()) != found0.end());
         REQUIRE(found0.find(n2t.GetDefinition()) != found0.end());
         REQUIRE(found0.find(n3t.GetDefinition()) != found0.end());
         REQUIRE(found1.size() == 0);//TODO maybe allow for :: operator to disambiguate to the element in global scope?
         /*REQUIRE(found1.find(n0t.GetDefinition()) != found1.end());
         REQUIRE(found1.find(n1t.GetDefinition()) != found1.end());
         REQUIRE(found1.find(n2t.GetDefinition()) != found1.end());
         REQUIRE(found1.find(n3t.GetDefinition()) != found1.end());*/
         REQUIRE(found2.size() == 2);
         REQUIRE(found2.find(vvv.GetDefinition()) != found2.end());
         REQUIRE(found2.find(n1c.GetDefinition()) != found2.end());
         REQUIRE(found3.size() == 2);
         REQUIRE(found4.size() == 2);
         REQUIRE(found5.size() == 2);
         REQUIRE(found6.size() == 1);
      }
      
      WHEN("Attempting to disambiguate token") {
         REQUIRE(RTTI::Registry::DisambiguateMeta("emptytype"));
         REQUIRE_THROWS(RTTI::Registry::DisambiguateMeta("::emptytype"));
         REQUIRE(RTTI::Registry::DisambiguateMeta("testcreate"));
         REQUIRE_THROWS(RTTI::Registry::DisambiguateMeta("one"));
         REQUIRE(RTTI::Registry::DisambiguateMeta("YetAnotherNamedType::one"));
         REQUIRE(RTTI::Registry::DisambiguateMeta("ImplicitlyReflectedData::one"));
         REQUIRE_THROWS(RTTI::Registry::DisambiguateMeta("MyType::one"));
         REQUIRE_THROWS(RTTI::Registry::DisambiguateMeta("two"));
         REQUIRE_THROWS(RTTI::Registry::DisambiguateMeta("three"));
         REQUIRE(RTTI::Registry::DisambiguateMeta("MyType"));
      }

      WHEN("Meta is retrieved by reflected file extension") {
         auto ImplicitlyReflectedDataWithTraits_meta
            = MetaDataOf<ImplicitlyReflectedDataWithTraits>();
         auto CheckingWhatGetsInherited_meta
            = MetaDataOf<CheckingWhatGetsInherited>();
         auto ImplicitlyReflectedData_meta
            = MetaDataOf<ImplicitlyReflectedData>();
         auto ConvertibleData_meta
            = MetaDataOf<ConvertibleData>();
         auto CheckingWhatConverterGetsInherited_meta
            = MetaDataOf<CheckingWhatConverterGetsInherited>();

         auto foundnonexistent = RTTI::Registry::ResolveFileExtension("whatever");
         REQUIRE(foundnonexistent.empty());

         auto foundtxt = RTTI::Registry::ResolveFileExtension("txt");
         REQUIRE(foundtxt.size() == 2);
         REQUIRE(foundtxt.contains(ImplicitlyReflectedDataWithTraits_meta.GetDefinition()));
         REQUIRE(foundtxt.contains(CheckingWhatGetsInherited_meta.GetDefinition()));

         auto foundpdf = RTTI::Registry::ResolveFileExtension("PDF");
         REQUIRE(foundpdf.size() == 2);
         REQUIRE(foundpdf.contains(ImplicitlyReflectedDataWithTraits_meta.GetDefinition()));
         REQUIRE(foundpdf.contains(CheckingWhatGetsInherited_meta.GetDefinition()));

         auto foundase = RTTI::Registry::ResolveFileExtension("ase");
         REQUIRE(foundase.size() == 3);
         REQUIRE(foundase.contains(ImplicitlyReflectedData_meta.GetDefinition()));
         REQUIRE(foundase.contains(ConvertibleData_meta.GetDefinition()));
         REQUIRE(foundase.contains(CheckingWhatConverterGetsInherited_meta.GetDefinition()));
      }
   }
}

SCENARIO("Resolving data tokens by qualified suffix") {
   const auto first  = MetaDataOf<ResolveTestA::Shared::Item>();
   const auto second = MetaDataOf<ResolveTestB::Shared::Item>();
   const auto unique = MetaDataOf<ResolveTestA::Other::Unique>();
   const auto exact  = MetaDataOf<ResolveExact::Item>();
   (void) MetaDataOf<ResolveTestA::ResolveExact::Item>();

   REQUIRE(first  == RTTI::Registry::ResolveMetaDataToken("ResolveTestA::Shared::Item"));
   REQUIRE(second == RTTI::Registry::ResolveMetaDataToken("resolvetestb::shared::item"));
   REQUIRE(unique == RTTI::Registry::ResolveMetaDataToken("other::unique"));
   REQUIRE(exact  == RTTI::Registry::ResolveMetaDataToken("ResolveExact::Item"));
   REQUIRE_THROWS(RTTI::Registry::ResolveMetaDataToken("Shared::Item"));
   REQUIRE(nullptr == RTTI::Registry::ResolveMetaDataToken("Missing::Unique"));
   REQUIRE(nullptr == RTTI::Registry::ResolveMetaDataToken("ther::Unique"));
   REQUIRE(nullptr == RTTI::Registry::ResolveMetaDataToken("::Other::Unique"));
   REQUIRE(nullptr == RTTI::Registry::ResolveMetaDataToken("Unique"));
}

SCENARIO("Testing operators") {
   GIVEN("Reflected verb with positive and negative operator") {
      const auto vvv = MetaVerbOf<Verbs::TestCreate>();

      WHEN("Meta is retrieved by operator token, that is not case-sensitive and ignores spaces/tabs/escapes") {
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("+~+"));
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("-~-"));
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("      +~+"));
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("  -~-"));
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("      +~+     "));
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("  -~- "));
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("\t\t +~+ \n   \t\t "));
         REQUIRE(vvv == RTTI::Registry::GetMetaVerbByToken("\t\t  -~- \n\t\t"));
         REQUIRE(nullptr == RTTI::Registry::GetMetaVerbByToken("="));
      }
   }
}

SCENARIO("Testing constants reflected from another translation unit") {
   GIVEN("ImplicitlyReflectedData") {
      const auto vvv = MetaDataOf<ImplicitlyReflectedData>();

      WHEN("Meta is retrieved by constant token") {
         REQUIRE(RTTI::Registry::GetMetaConstByToken("ImplicitlyReflectedData::One"));
         REQUIRE(RTTI::Registry::GetMetaConstByToken("ImplicitlyReflectedData::Two"));
         REQUIRE(RTTI::Registry::GetMetaConstByToken("ImplicitlyReflectedData::Three"));
         REQUIRE(CMeta(RTTI::Registry::GetMetaConstByToken("ImplicitlyReflectedData::One")).GetType() == vvv);
         REQUIRE(CMeta(RTTI::Registry::GetMetaConstByToken("ImplicitlyReflectedData::Two")).GetType() == vvv);
         REQUIRE(CMeta(RTTI::Registry::GetMetaConstByToken("ImplicitlyReflectedData::Three")).GetType() == vvv);
      }
   }
}
#endif

SCENARIO("Modifying a data type at runtime") {
   //TODO eventually. must be constrained for the boundary-specific reflection - you can never modify master records, and any modification
   //TODO must ensure binary compatibility. in other words - all you can do is extend, never override.
   //TODO if definitions differ too much in abilities, they will be executed in an disjunctive manner and user can pick
   //TODO desired result on per-context basis if results differ
}
