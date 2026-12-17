# Specification Quality Checklist: Kiosk ("Take a ticket")

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs)
- [x] Focused on user value and business needs
- [x] Written for non-technical stakeholders
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined
- [x] Edge cases are identified
- [x] Scope is clearly bounded
- [x] Dependencies and assumptions identified

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows
- [x] Feature meets measurable outcomes defined in Success Criteria
- [x] No implementation details leak into specification

## Notes

- The clarifications from the 2026-12-10 session are in the spec: names in each language,
  priority categories, the ticket screen (8 s, or 20 s after a print failure), and jiro's app
  as the base.
- The spec names a few project terms on purpose (the Go API, `kiosk_window`, setting keys), as
  the 001 and 002 specs do. The contract is the project's shared vocabulary, and the
  constitution requires contract-first.
- Open for `/speckit-plan`: FR-004 needs an "OK" text and a "note your number" text, and
  neither exists in `contracts/strings.json`. Following the contract-first rule, add them to
  the contract first.
