# lexicon.tl — TruthEngine word-level lexicon (program Target 2)
# Date: 2027-01-01
# Created: 2027-01-01
# Revised: 2027-01-01
#
# Plain TL facts. Load into its own TlKB (separate from the world KB) through
# the existing TL parser; Layer 2 helpers are truth_lexicon_load() and
# truth_lexicon_lookup() in include/truth_engine.h.
#
# Identifier convention:
#   - Word forms, lemmas, predicate symbols, classes: UPPERCASE.
#   - Slot labels and glosses: lowercase.
#   - TL fact arguments must be identifiers, so numeric values use N-tokens:
#     arity A1..A4, slot position P1..P4.
#   - A multi-word value uses an underscore (for example tap_dancer).

# ------------------------------------------------------------------
# Word forms: LexWord(WORD, LEMMA, CLASS)
# CLASS is one of: NOUN, VERB, ADJECTIVE, ADVERB, PREPOSITION, COPULA,
# DETERMINER, CONJUNCTION, TEMPORAL, POSSESSIVE.
# Copula/tense forms map to lemma BE; a copula adds no predicate.
# ------------------------------------------------------------------

# Verb inflections (present, third-person, past, participle, -ing)
LexWord(WORK, WORK, VERB).
LexWord(WORKS, WORK, VERB).
LexWord(WORKED, WORK, VERB).
LexWord(WORKING, WORK, VERB).

LexWord(STUDY, STUDY, VERB).
LexWord(STUDIES, STUDY, VERB).
LexWord(STUDIED, STUDY, VERB).
LexWord(STUDYING, STUDY, VERB).

LexWord(BORN, BORN, VERB).

LexWord(TOTAL, TOTAL, VERB).
LexWord(TOTALS, TOTAL, VERB).
LexWord(TOTALED, TOTAL, VERB).
LexWord(TOTALING, TOTAL, VERB).

LexWord(HAVE, HAVE, VERB).
LexWord(HAS, HAVE, VERB).
LexWord(HAD, HAVE, VERB).
LexWord(HAVING, HAVE, VERB).

LexWord(SELL, SELL, VERB).
LexWord(SELLS, SELL, VERB).
LexWord(SOLD, SELL, VERB).
LexWord(SELLING, SELL, VERB).

LexWord(NOMINATE, NOMINATE, VERB).
LexWord(NOMINATES, NOMINATE, VERB).
LexWord(NOMINATED, NOMINATE, VERB).
LexWord(NOMINATING, NOMINATE, VERB).

LexWord(COMPETE, COMPETE, VERB).
LexWord(COMPETES, COMPETE, VERB).
LexWord(COMPETED, COMPETE, VERB).
LexWord(COMPETING, COMPETE, VERB).

# Copula / auxiliary be (copula adds no predicate; tense fills the time slot)
LexWord(BE, BE, COPULA).
LexWord(IS, BE, COPULA).
LexWord(ARE, BE, COPULA).
LexWord(WAS, BE, COPULA).
LexWord(WERE, BE, COPULA).
LexWord(BEEN, BE, COPULA).

# Nouns (singular and plural)
LexWord(ACTRESS, ACTRESS, NOUN).
LexWord(ACTRESSES, ACTRESS, NOUN).
LexWord(ACTOR, ACTOR, NOUN).
LexWord(ACTORS, ACTOR, NOUN).
LexWord(ARTIST, ARTIST, NOUN).
LexWord(ARTISTS, ARTIST, NOUN).
LexWord(DANCER, DANCER, NOUN).
LexWord(DANCERS, DANCER, NOUN).
LexWord(CHILD, CHILD, NOUN).
LexWord(CHILDREN, CHILD, NOUN).
LexWord(FILM, FILM, NOUN).
LexWord(FILMS, FILM, NOUN).
LexWord(SCHOOL, SCHOOL, NOUN).
LexWord(SCHOOLS, SCHOOL, NOUN).
LexWord(STUDENT, STUDENT, NOUN).
LexWord(STUDENTS, STUDENT, NOUN).
LexWord(NUMBER, NUMBER, NOUN).
LexWord(NUMBERS, NUMBER, NOUN).
LexWord(SPEAKER, SPEAKER, NOUN).
LexWord(SPEAKERS, SPEAKER, NOUN).
LexWord(CLOTHING, CLOTHING, NOUN).
LexWord(TAP, TAP, NOUN).
LexWord(TAP_DANCER, TAP_DANCER, NOUN).
LexWord(DECEMBER, DECEMBER, NOUN).
LexWord(MONTH, MONTH, NOUN).
LexWord(MINUTE, MINUTE, NOUN).
LexWord(MINUTES, MINUTE, NOUN).
LexWord(READ, READ, VERB).

# Prepositions (slot labels, not predicate words)
LexWord(IN, IN, PREPOSITION).
LexWord(AT, AT, PREPOSITION).
LexWord(WITH, WITH, PREPOSITION).
LexWord(FOR, FOR, PREPOSITION).
LexWord(OF, OF, PREPOSITION).
LexWord(ON, ON, PREPOSITION).

# Determiners, conjunction, possessive, temporal, hedge
LexWord(A, A, DETERMINER).
LexWord(AN, AN, DETERMINER).
LexWord(THE, THE, DETERMINER).
LexWord(AND, AND, CONJUNCTION).
LexWord(POSSESSIVE_S, POSSESSIVE, POSSESSIVE).
LexWord(FORMER, FORMER, TEMPORAL).
LexWord(AROUND, AROUND, ADVERB).

# ------------------------------------------------------------------
# Word sense (minimal; homonym pair minute/read kept as examples)
# LexSense(SENSE_ID, LEMMA, GLOSS)
# ------------------------------------------------------------------

LexSense(SENSE_ACTRESS_01, ACTRESS, person_who_acts).
LexSense(SENSE_ACTOR_01, ACTOR, person_who_acts).
LexSense(SENSE_ARTIST_01, ARTIST, person_who_makes_art).
LexSense(SENSE_DANCER_01, DANCER, person_who_dances).
LexSense(SENSE_CHILD_01, CHILD, young_person).
LexSense(SENSE_SPEAKER_01, SPEAKER, person_who_speaks).
LexSense(SENSE_TOTAL_01, TOTAL, amount_to).
LexSense(SENSE_BORN_01, BORN, come_into_life).
LexSense(SENSE_MINUTE_01, MINUTE, unit_of_time).
LexSense(SENSE_MINUTE_02, MINUTE, very_small).
LexSense(SENSE_READ_01, READ, present_tense_verb).
LexSense(SENSE_READ_02, READ, past_tense_verb).

# ------------------------------------------------------------------
# Predicate frames: LexFrame(PRED, ARITY_TOKEN, TIME_FLAG)
# TIME_FLAG is TIME (has a time slot) or TIMELESS.
# ------------------------------------------------------------------

LexFrame(WORK, A3, TIME).
LexFrame(STUDY, A3, TIME).
LexFrame(BORN, A3, TIME).
LexFrame(ACTRESS, A2, TIME).
LexFrame(ACTOR, A2, TIME).
LexFrame(ARTIST, A2, TIME).
LexFrame(DANCER, A2, TIME).
LexFrame(TOTAL, A3, TIME).
LexFrame(HAVE, A4, TIME).
LexFrame(SELL, A3, TIME).
LexFrame(NOMINATE, A3, TIME).
LexFrame(COMPETE, A3, TIME).
LexFrame(FILM, A1, TIMELESS).
LexFrame(CHILD, A1, TIMELESS).
LexFrame(MINUTE, A2, TIME).
LexFrame(READ, A2, TIME).

# ------------------------------------------------------------------
# Frame slots: LexSlot(PRED, POSITION_TOKEN, SLOT_LABEL)
# 1-based position; labels are lowercase. A frame that says TIME has a
# final slot named time.
# ------------------------------------------------------------------

LexSlot(WORK, P1, subject).
LexSlot(WORK, P2, with).
LexSlot(WORK, P3, time).

LexSlot(STUDY, P1, subject).
LexSlot(STUDY, P2, at).
LexSlot(STUDY, P3, time).

LexSlot(BORN, P1, subject).
LexSlot(BORN, P2, in).
LexSlot(BORN, P3, time).

LexSlot(ACTRESS, P1, subject).
LexSlot(ACTRESS, P2, time).

LexSlot(ACTOR, P1, subject).
LexSlot(ACTOR, P2, time).

LexSlot(ARTIST, P1, subject).
LexSlot(ARTIST, P2, time).

LexSlot(DANCER, P1, subject).
LexSlot(DANCER, P2, time).

LexSlot(TOTAL, P1, subject).
LexSlot(TOTAL, P2, at).
LexSlot(TOTAL, P3, time).

LexSlot(HAVE, P1, subject).
LexSlot(HAVE, P2, object).
LexSlot(HAVE, P3, in).
LexSlot(HAVE, P4, time).

LexSlot(SELL, P1, subject).
LexSlot(SELL, P2, object).
LexSlot(SELL, P3, time).

LexSlot(NOMINATE, P1, subject).
LexSlot(NOMINATE, P2, for).
LexSlot(NOMINATE, P3, time).

LexSlot(COMPETE, P1, subject).
LexSlot(COMPETE, P2, in).
LexSlot(COMPETE, P3, time).

LexSlot(FILM, P1, subject).
LexSlot(CHILD, P1, subject).

LexSlot(MINUTE, P1, subject).
LexSlot(MINUTE, P2, time).

LexSlot(READ, P1, subject).
LexSlot(READ, P2, time).

# ------------------------------------------------------------------
# Preposition word -> slot label: LexPrep(WORD, SLOT_LABEL)
# ------------------------------------------------------------------

LexPrep(IN, in).
LexPrep(AT, at).
LexPrep(WITH, with).
LexPrep(FOR, for).
LexPrep(OF, of).
LexPrep(ON, on).

# ------------------------------------------------------------------
# Modifier words: LexModifier(WORD, PREDICATE, ARITY_TOKEN)
# A modifier word becomes its own predicate (own TL relation).
# ------------------------------------------------------------------

LexModifier(FILM, FILM, A1).
LexModifier(CHILD, CHILD, A1).
LexModifier(AROUND, AROUND, A1).

# ------------------------------------------------------------------
# Noun hypernyms (minimal): LexHypernym(NOUN, HYPERNYM)
# ------------------------------------------------------------------

LexHypernym(ACTRESS, PERSON).
LexHypernym(ACTOR, PERSON).
LexHypernym(ARTIST, PERSON).
LexHypernym(DANCER, PERSON).
LexHypernym(CHILD, PERSON).
LexHypernym(SPEAKER, PERSON).
LexHypernym(STUDENT, PERSON).
LexHypernym(TAP_DANCER, DANCER).
LexHypernym(SCHOOL, ORGANIZATION).
LexHypernym(CLOTHING, THING).
LexHypernym(FILM, WORK).
LexHypernym(NUMBER, QUANTITY).
LexHypernym(DECEMBER, MONTH).
LexHypernym(MINUTE, TIME).
LexHypernym(PERSON, ENTITY).
LexHypernym(ORGANIZATION, ENTITY).
LexHypernym(THING, ENTITY).
LexHypernym(WORK, ENTITY).
LexHypernym(QUANTITY, ENTITY).
LexHypernym(TIME, ENTITY).

# ------------------------------------------------------------------
# Compound nouns (decision for KU-W1): LexCompound(PART, HEAD, COMPOUND)
# tap dancer -> lexically one noun symbol tap_dancer (with underscore).
# ------------------------------------------------------------------

LexCompound(TAP, DANCER, TAP_DANCER).

# ------------------------------------------------------------------
# Temporal words (decision for KU-W2): LexTemporal(WORD, KIND)
# former = past_not_now: held at a past time and not at claim time.
# ------------------------------------------------------------------

LexTemporal(FORMER, past_not_now).

# ------------------------------------------------------------------
# HalluMix atom corpus frames (program plan 2027-01-01)
# General single-word predicates from the HalluMix evidence records:
# evidence noun/verb/preposition lemmas become frames with named slots.
# ------------------------------------------------------------------

# Word forms
LexWord(DRINK, DRINK, VERB).
LexWord(DRINKS, DRINK, VERB).
LexWord(DRANK, DRINK, VERB).
LexWord(DRUNK, DRINK, VERB).
LexWord(DRINKING, DRINK, VERB).
LexWord(MAYOR, MAYOR, NOUN).
LexWord(MAYORS, MAYOR, NOUN).
LexWord(POPULAR, POPULAR, ADJECTIVE).
LexWord(PLAY, PLAY, VERB).
LexWord(PLAYS, PLAY, VERB).
LexWord(PLAYED, PLAY, VERB).
LexWord(PLAYING, PLAY, VERB).
LexWord(FATHER, FATHER, NOUN).
LexWord(FATHERS, FATHER, NOUN).
LexWord(NOVELIST, NOVELIST, NOUN).
LexWord(NOVELISTS, NOVELIST, NOUN).
LexWord(CRITICISE, CRITICISE, VERB).
LexWord(CRITICISES, CRITICISE, VERB).
LexWord(CRITICISED, CRITICISE, VERB).
LexWord(CRITICISING, CRITICISE, VERB).
LexWord(STATEMENT, STATEMENT, NOUN).
LexWord(STATEMENTS, STATEMENT, NOUN).
LexWord(USE, USE, VERB).
LexWord(USES, USE, VERB).
LexWord(USED, USE, VERB).
LexWord(USING, USE, VERB).
LexWord(TOOL, TOOL, NOUN).
LexWord(TOOLS, TOOL, NOUN).
LexWord(HAMMER, HAMMER, NOUN).
LexWord(HAMMERS, HAMMER, NOUN).
LexWord(SMILE, SMILE, VERB).
LexWord(SMILES, SMILE, VERB).
LexWord(SMILED, SMILE, VERB).
LexWord(SMILING, SMILE, VERB).
LexWord(BREATHE, BREATHE, VERB).
LexWord(BREATHES, BREATHE, VERB).
LexWord(BREATHED, BREATHE, VERB).
LexWord(BREATHING, BREATHE, VERB).
LexWord(TRY, TRY, VERB).
LexWord(TRIES, TRY, VERB).
LexWord(TRIED, TRY, VERB).
LexWord(TRYING, TRY, VERB).
LexWord(EXTINGUISH, EXTINGUISH, VERB).
LexWord(EXTINGUISHES, EXTINGUISH, VERB).
LexWord(EXTINGUISHED, EXTINGUISH, VERB).
LexWord(EXTINGUISHING, EXTINGUISH, VERB).
LexWord(HAZARDOUS, HAZARDOUS, ADJECTIVE).
LexWord(TRAFFIC, TRAFFIC, NOUN).
LexWord(DISCUSS, DISCUSS, VERB).
LexWord(DISCUSSES, DISCUSS, VERB).
LexWord(DISCUSSED, DISCUSS, VERB).
LexWord(DISCUSSING, DISCUSS, VERB).
LexWord(IMPROVE, IMPROVE, VERB).
LexWord(IMPROVES, IMPROVE, VERB).
LexWord(IMPROVED, IMPROVE, VERB).
LexWord(IMPROVING, IMPROVE, VERB).
LexWord(SIT, SIT, VERB).
LexWord(SITS, SIT, VERB).
LexWord(SAT, SIT, VERB).
LexWord(SITTING, SIT, VERB).
LexWord(READING, READ, VERB).
LexWord(CANDIDATE, CANDIDATE, NOUN).
LexWord(CANDIDATES, CANDIDATE, NOUN).
LexWord(APPEAL, APPEAL, VERB).
LexWord(APPEALS, APPEAL, VERB).
LexWord(APPEALED, APPEAL, VERB).
LexWord(APPEALING, APPEAL, VERB).
LexWord(HOLD, HOLD, VERB).
LexWord(HOLDS, HOLD, VERB).
LexWord(HELD, HOLD, VERB).
LexWord(HOLDING, HOLD, VERB).
LexWord(EXHAUST, EXHAUST, VERB).
LexWord(EXHAUSTS, EXHAUST, VERB).
LexWord(EXHAUSTED, EXHAUST, VERB).
LexWord(EXHAUSTING, EXHAUST, VERB).
LexWord(WANT, WANT, VERB).
LexWord(WANTS, WANT, VERB).
LexWord(WANTED, WANT, VERB).
LexWord(WANTING, WANT, VERB).
LexWord(TRAVEL, TRAVEL, VERB).
LexWord(TRAVELS, TRAVEL, VERB).
LexWord(TRAVELED, TRAVEL, VERB).
LexWord(TRAVELING, TRAVEL, VERB).
LexWord(TRAVELLED, TRAVEL, VERB).
LexWord(TRAVELLING, TRAVEL, VERB).
LexWord(TRIPLE, TRIPLE, VERB).
LexWord(TRIPLES, TRIPLE, VERB).
LexWord(TRIPLED, TRIPLE, VERB).
LexWord(TRIPLING, TRIPLE, VERB).
LexWord(SLEEP, SLEEP, VERB).
LexWord(SLEEPS, SLEEP, VERB).
LexWord(SLEPT, SLEEP, VERB).
LexWord(SLEEPING, SLEEP, VERB).
LexWord(RUN, RUN, VERB).
LexWord(RUNS, RUN, VERB).
LexWord(RAN, RUN, VERB).
LexWord(RUNNING, RUN, VERB).

# Predicate frames
LexFrame(DRINK, A2, TIME).
LexFrame(AT, A3, TIME).
LexFrame(MAYOR, A3, TIME).
LexFrame(IN, A3, TIME).
LexFrame(POPULAR, A3, TIME).
LexFrame(PLAY, A3, TIME).
LexFrame(FATHER, A3, TIME).
LexFrame(NOVELIST, A1, TIMELESS).
LexFrame(CRITICISE, A3, TIME).
LexFrame(STATEMENT, A3, TIME).
LexFrame(USE, A3, TIME).
LexFrame(TOOL, A1, TIMELESS).
LexFrame(HAMMER, A1, TIMELESS).
LexFrame(SMILE, A2, TIME).
LexFrame(BREATHE, A2, TIME).
LexFrame(TRY, A2, TIME).
LexFrame(EXTINGUISH, A3, TIME).
LexFrame(HAZARDOUS, A3, TIME).
LexFrame(TRAFFIC, A3, TIME).
LexFrame(DISCUSS, A3, TIME).
LexFrame(IMPROVE, A2, TIME).
LexFrame(SIT, A3, TIME).
LexFrame(CANDIDATE, A1, TIMELESS).
LexFrame(APPEAL, A3, TIME).
LexFrame(HOLD, A3, TIME).
LexFrame(EXHAUST, A2, TIME).
LexFrame(WANT, A3, TIME).
LexFrame(TRAVEL, A3, TIME).
LexFrame(TRIPLE, A3, TIME).
LexFrame(SLEEP, A2, TIME).
LexFrame(RUN, A3, TIME).

# Frame slots
LexSlot(DRINK, P1, subject).
LexSlot(DRINK, P2, time).

LexSlot(AT, P1, subject).
LexSlot(AT, P2, place).
LexSlot(AT, P3, time).

LexSlot(MAYOR, P1, subject).
LexSlot(MAYOR, P2, object).
LexSlot(MAYOR, P3, time).

LexSlot(IN, P1, subject).
LexSlot(IN, P2, object).
LexSlot(IN, P3, time).

LexSlot(POPULAR, P1, subject).
LexSlot(POPULAR, P2, with).
LexSlot(POPULAR, P3, time).

LexSlot(PLAY, P1, subject).
LexSlot(PLAY, P2, object).
LexSlot(PLAY, P3, time).

LexSlot(FATHER, P1, subject).
LexSlot(FATHER, P2, of).
LexSlot(FATHER, P3, time).

LexSlot(NOVELIST, P1, subject).

LexSlot(CRITICISE, P1, subject).
LexSlot(CRITICISE, P2, object).
LexSlot(CRITICISE, P3, time).

LexSlot(STATEMENT, P1, subject).
LexSlot(STATEMENT, P2, object).
LexSlot(STATEMENT, P3, time).

LexSlot(USE, P1, subject).
LexSlot(USE, P2, object).
LexSlot(USE, P3, time).

LexSlot(TOOL, P1, subject).
LexSlot(HAMMER, P1, subject).

LexSlot(SMILE, P1, subject).
LexSlot(SMILE, P2, time).

LexSlot(BREATHE, P1, subject).
LexSlot(BREATHE, P2, time).

LexSlot(TRY, P1, subject).
LexSlot(TRY, P2, time).

LexSlot(EXTINGUISH, P1, subject).
LexSlot(EXTINGUISH, P2, object).
LexSlot(EXTINGUISH, P3, time).

LexSlot(HAZARDOUS, P1, subject).
LexSlot(HAZARDOUS, P2, on).
LexSlot(HAZARDOUS, P3, time).

LexSlot(TRAFFIC, P1, subject).
LexSlot(TRAFFIC, P2, with).
LexSlot(TRAFFIC, P3, time).

LexSlot(DISCUSS, P1, subject).
LexSlot(DISCUSS, P2, object).
LexSlot(DISCUSS, P3, time).

LexSlot(IMPROVE, P1, subject).
LexSlot(IMPROVE, P2, time).

LexSlot(SIT, P1, subject).
LexSlot(SIT, P2, on).
LexSlot(SIT, P3, time).

LexSlot(CANDIDATE, P1, subject).

LexSlot(APPEAL, P1, subject).
LexSlot(APPEAL, P2, as).
LexSlot(APPEAL, P3, time).

LexSlot(HOLD, P1, subject).
LexSlot(HOLD, P2, object).
LexSlot(HOLD, P3, time).

LexSlot(EXHAUST, P1, subject).
LexSlot(EXHAUST, P2, time).

LexSlot(WANT, P1, subject).
LexSlot(WANT, P2, object).
LexSlot(WANT, P3, time).

LexSlot(TRAVEL, P1, subject).
LexSlot(TRAVEL, P2, in).
LexSlot(TRAVEL, P3, time).

LexSlot(TRIPLE, P1, subject).
LexSlot(TRIPLE, P2, in).
LexSlot(TRIPLE, P3, time).

LexSlot(SLEEP, P1, subject).
LexSlot(SLEEP, P2, time).

LexSlot(RUN, P1, subject).
LexSlot(RUN, P2, for).
LexSlot(RUN, P3, time).

# ------------------------------------------------------------------
# FEVER claim frames (2027-01-01, lexicographer annotation of the remaining
# 48 claims; general single-word predicates and named slots)
# ------------------------------------------------------------------

# Word forms
LexWord(PRODUCE, PRODUCE, VERB).
LexWord(PRODUCES, PRODUCE, VERB).
LexWord(PRODUCED, PRODUCE, VERB).
LexWord(PRODUCING, PRODUCE, VERB).
LexWord(DEBUT, DEBUT, NOUN).
LexWord(DEBUTS, DEBUT, NOUN).
LexWord(SINGLE, SINGLE, NOUN).
LexWord(SINGLES, SINGLE, NOUN).
LexWord(THREATEN, THREATEN, VERB).
LexWord(THREATENS, THREATEN, VERB).
LexWord(THREATENED, THREATEN, VERB).
LexWord(THREATENING, THREATEN, VERB).
LexWord(BUILD, BUILD, VERB).
LexWord(BUILDS, BUILD, VERB).
LexWord(BUILT, BUILD, VERB).
LexWord(BUILDING, BUILD, VERB).
LexWord(NARRATE, NARRATE, VERB).
LexWord(NARRATES, NARRATE, VERB).
LexWord(NARRATED, NARRATE, VERB).
LexWord(NARRATING, NARRATE, VERB).
LexWord(RELEASE, RELEASE, VERB).
LexWord(RELEASES, RELEASE, VERB).
LexWord(RELEASED, RELEASE, VERB).
LexWord(RELEASING, RELEASE, VERB).
LexWord(MUSICIAN, MUSICIAN, NOUN).
LexWord(MUSICIANS, MUSICIAN, NOUN).
LexWord(PROMOTE, PROMOTE, VERB).
LexWord(PROMOTES, PROMOTE, VERB).
LexWord(PROMOTED, PROMOTE, VERB).
LexWord(PROMOTING, PROMOTE, VERB).
LexWord(COUNTRY, COUNTRY, NOUN).
LexWord(COUNTRIES, COUNTRY, NOUN).
LexWord(TOUR, TOUR, NOUN).
LexWord(TOURS, TOUR, NOUN).
LexWord(COMMISSION, COMMISSION, VERB).
LexWord(COMMISSIONS, COMMISSION, VERB).
LexWord(COMMISSIONED, COMMISSION, VERB).
LexWord(COMMISSIONING, COMMISSION, VERB).
LexWord(ESTABLISH, ESTABLISH, VERB).
LexWord(ESTABLISHES, ESTABLISH, VERB).
LexWord(ESTABLISHED, ESTABLISH, VERB).
LexWord(ESTABLISHING, ESTABLISH, VERB).
LexWord(MAKE, MAKE, VERB).
LexWord(MAKES, MAKE, VERB).
LexWord(MADE, MAKE, VERB).
LexWord(MAKING, MAKE, VERB).
LexWord(DIRECT, DIRECT, VERB).
LexWord(DIRECTS, DIRECT, VERB).
LexWord(DIRECTED, DIRECT, VERB).
LexWord(DIRECTING, DIRECT, VERB).
LexWord(ABOUT, ABOUT, PREPOSITION).
LexWord(WRITE, WRITE, VERB).
LexWord(WRITES, WRITE, VERB).
LexWord(WROTE, WRITE, VERB).
LexWord(WRITTEN, WRITE, VERB).
LexWord(WRITING, WRITE, VERB).
LexWord(GHIBLI, GHIBLI, NOUN).
LexWord(CREDIT, CREDIT, VERB).
LexWord(CREDITS, CREDIT, VERB).
LexWord(CREDITED, CREDIT, VERB).
LexWord(CREDITING, CREDIT, VERB).
LexWord(FOUND, FOUND, VERB).
LexWord(FOUNDS, FOUND, VERB).
LexWord(FOUNDED, FOUND, VERB).
LexWord(FOUNDING, FOUND, VERB).
LexWord(FILMED, FILMED, VERB).
LexWord(GROUPING, GROUPING, NOUN).
LexWord(GROUPINGS, GROUPING, NOUN).
LexWord(BALLOON, BALLOON, NOUN).
LexWord(BALLOONS, BALLOON, NOUN).
LexWord(MODEL, MODEL, VERB).
LexWord(MODELS, MODEL, VERB).
LexWord(MODELED, MODEL, VERB).
LexWord(MODELING, MODEL, VERB).
LexWord(MODELLED, MODEL, VERB).
LexWord(MODELLING, MODEL, VERB).
LexWord(GROUP, GROUP, NOUN).
LexWord(GROUPS, GROUP, NOUN).
LexWord(WIN, WIN, VERB).
LexWord(WINS, WIN, VERB).
LexWord(WON, WIN, VERB).
LexWord(WINNING, WIN, VERB).
LexWord(HOME, HOME, NOUN).
LexWord(HOMES, HOME, NOUN).
LexWord(BECOME, BECOME, VERB).
LexWord(BECOMES, BECOME, VERB).
LexWord(BECAME, BECOME, VERB).
LexWord(BECOMING, BECOME, VERB).
LexWord(MINISTER, MINISTER, NOUN).
LexWord(MINISTERS, MINISTER, NOUN).
LexWord(STAR, STAR, VERB).
LexWord(STARS, STAR, VERB).
LexWord(STARRED, STAR, VERB).
LexWord(STARRING, STAR, VERB).
LexWord(WHEN, WHEN, TEMPORAL).
LexWord(SEARCH, SEARCH, VERB).
LexWord(SEARCHES, SEARCH, VERB).
LexWord(SEARCHED, SEARCH, VERB).
LexWord(SEARCHING, SEARCH, VERB).
LexWord(DOCTOR, DOCTOR, NOUN).
LexWord(DOCTORS, DOCTOR, NOUN).

# Prepositions
LexPrep(BY, by).
LexPrep(FROM, from).
LexPrep(TO, to).
LexPrep(DURING, during).
LexPrep(NEAR, near).
LexPrep(ABOUT, about).

# Predicate frames
LexFrame(PRODUCE, A3, TIME).
LexFrame(DEBUT, A3, TIME).
LexFrame(SINGLE, A3, TIME).
LexFrame(THREATEN, A3, TIME).
LexFrame(BUILD, A3, TIME).
LexFrame(NARRATE, A3, TIME).
LexFrame(RELEASE, A2, TIME).
LexFrame(MUSICIAN, A2, TIME).
LexFrame(PROMOTE, A3, TIME).
LexFrame(COUNTRY, A2, TIME).
LexFrame(TOUR, A3, TIME).
LexFrame(COMMISSION, A3, TIME).
LexFrame(ESTABLISH, A3, TIME).
LexFrame(MAKE, A3, TIME).
LexFrame(DIRECT, A4, TIME).
LexFrame(ABOUT, A3, TIME).
LexFrame(WRITE, A4, TIME).
LexFrame(GHIBLI, A3, TIME).
LexFrame(CREDIT, A3, TIME).
LexFrame(FOUND, A2, TIME).
LexFrame(FILMED, A3, TIME).
LexFrame(GROUPING, A4, TIME).
LexFrame(BALLOON, A2, TIME).
LexFrame(MODEL, A3, TIME).
LexFrame(GROUP, A2, TIME).
LexFrame(WIN, A3, TIME).
LexFrame(HOME, A3, TIME).
LexFrame(BECOME, A5, TIME).
LexFrame(MINISTER, A2, TIME).
LexFrame(ON, A3, TIME).
LexFrame(STAR, A3, TIME).
LexFrame(WHEN, A3, TIME).
LexFrame(SEARCH, A4, TIME).
LexFrame(DOCTOR, A2, TIME).

# Frame slots
LexSlot(PRODUCE, P1, subject).
LexSlot(PRODUCE, P2, by).
LexSlot(PRODUCE, P3, time).

LexSlot(DEBUT, P1, subject).
LexSlot(DEBUT, P2, of).
LexSlot(DEBUT, P3, time).

LexSlot(SINGLE, P1, subject).
LexSlot(SINGLE, P2, of).
LexSlot(SINGLE, P3, time).

LexSlot(THREATEN, P1, subject).
LexSlot(THREATEN, P2, object).
LexSlot(THREATEN, P3, time).

LexSlot(BUILD, P1, subject).
LexSlot(BUILD, P2, by).
LexSlot(BUILD, P3, time).

LexSlot(NARRATE, P1, subject).
LexSlot(NARRATE, P2, object).
LexSlot(NARRATE, P3, time).

LexSlot(RELEASE, P1, subject).
LexSlot(RELEASE, P2, time).

LexSlot(MUSICIAN, P1, subject).
LexSlot(MUSICIAN, P2, time).

LexSlot(PROMOTE, P1, subject).
LexSlot(PROMOTE, P2, object).
LexSlot(PROMOTE, P3, time).

LexSlot(COUNTRY, P1, subject).
LexSlot(COUNTRY, P2, time).

LexSlot(TOUR, P1, subject).
LexSlot(TOUR, P2, of).
LexSlot(TOUR, P3, time).

LexSlot(COMMISSION, P1, subject).
LexSlot(COMMISSION, P2, for).
LexSlot(COMMISSION, P3, time).

LexSlot(ESTABLISH, P1, subject).
LexSlot(ESTABLISH, P2, in).
LexSlot(ESTABLISH, P3, time).

LexSlot(MAKE, P1, subject).
LexSlot(MAKE, P2, object).
LexSlot(MAKE, P3, time).

LexSlot(DIRECT, P1, subject).
LexSlot(DIRECT, P2, by).
LexSlot(DIRECT, P3, near).
LexSlot(DIRECT, P4, time).

LexSlot(ABOUT, P1, subject).
LexSlot(ABOUT, P2, object).
LexSlot(ABOUT, P3, time).

LexSlot(WRITE, P1, subject).
LexSlot(WRITE, P2, by).
LexSlot(WRITE, P3, for).
LexSlot(WRITE, P4, time).

LexSlot(GHIBLI, P1, subject).
LexSlot(GHIBLI, P2, from).
LexSlot(GHIBLI, P3, time).

LexSlot(CREDIT, P1, subject).
LexSlot(CREDIT, P2, with).
LexSlot(CREDIT, P3, time).

LexSlot(FOUND, P1, subject).
LexSlot(FOUND, P2, time).

LexSlot(FILMED, P1, subject).
LexSlot(FILMED, P2, in).
LexSlot(FILMED, P3, time).

LexSlot(GROUPING, P1, subject).
LexSlot(GROUPING, P2, of).
LexSlot(GROUPING, P3, in).
LexSlot(GROUPING, P4, time).

LexSlot(BALLOON, P1, subject).
LexSlot(BALLOON, P2, time).

LexSlot(MODEL, P1, subject).
LexSlot(MODEL, P2, in).
LexSlot(MODEL, P3, time).

LexSlot(GROUP, P1, subject).
LexSlot(GROUP, P2, time).

LexSlot(WIN, P1, subject).
LexSlot(WIN, P2, object).
LexSlot(WIN, P3, time).

LexSlot(HOME, P1, subject).
LexSlot(HOME, P2, to).
LexSlot(HOME, P3, time).

LexSlot(BECOME, P1, subject).
LexSlot(BECOME, P2, object).
LexSlot(BECOME, P3, during).
LexSlot(BECOME, P4, in).
LexSlot(BECOME, P5, time).

LexSlot(MINISTER, P1, subject).
LexSlot(MINISTER, P2, time).

LexSlot(ON, P1, subject).
LexSlot(ON, P2, object).
LexSlot(ON, P3, time).

LexSlot(STAR, P1, subject).
LexSlot(STAR, P2, object).
LexSlot(STAR, P3, time).

LexSlot(WHEN, P1, subject).
LexSlot(WHEN, P2, object).
LexSlot(WHEN, P3, time).

LexSlot(SEARCH, P1, subject).
LexSlot(SEARCH, P2, for).
LexSlot(SEARCH, P3, in).
LexSlot(SEARCH, P4, time).

LexSlot(DOCTOR, P1, subject).
LexSlot(DOCTOR, P2, time).
