BeforeC(x, y) <- Before(x, y).
BeforeC(x, z) <- BeforeC(x, y), BeforeC(y, z).
Grandparent(x, z) <- ParentAt(x, y, t), ParentAt(y, z, u).
EntityClass(E00, Person).
EntityClass(E01, Person).
EntityClass(E02, Person).
EntityClass(E03, Person).
EntityClass(E04, Person).
EntityClass(E05, Person).
EntityClass(E06, Person).
EntityClass(E07, Person).
EntityClass(E08, Person).
EntityClass(E09, Person).
EntityClass(E10, Person).
EntityClass(E11, Person).
EntityClass(E12, Person).
EntityClass(E13, Person).
EntityClass(E14, Person).
EntityClass(E15, Person).
EntityClass(E16, Person).
EntityClass(E17, Person).
EntityClass(E18, Person).
EntityClass(E19, Person).
EntityClass(E20, Person).
EntityClass(E21, Person).
EntityClass(E22, Person).
EntityClass(E23, Person).
EntityClass(E24, Person).
EntityClass(E25, Person).
EntityClass(E26, Person).
EntityClass(E27, Person).
EntityClass(E28, Person).
EntityClass(E29, Person).
EntityClass(E30, Person).
EntityClass(E31, Person).
SchemaArg1(ParentAt, Person).
SchemaArg1(KnowsAt, Person).
SchemaArg1(LikesAt, Person).
SlotClass(ParentAt, Arg2, Person).
SlotClass(KnowsAt, Arg2, Person).
SlotClass(LikesAt, Arg2, Person).
SlotClass(ParentAt, Time, time).
SlotClass(KnowsAt, Time, time).
SlotClass(LikesAt, Time, time).
MentionText(E00, alice).
MentionText(E01, bernard).
MentionText(E02, carla).
MentionText(E03, derek).
MentionText(E04, elena).
MentionText(E05, frank).
MentionText(E06, grace).
MentionText(E07, henry).
MentionText(E08, irene).
MentionText(E09, jacob).
MentionText(E10, karen).
MentionText(E11, leonard).
MentionText(E12, mona).
MentionText(E13, nathan).
MentionText(E14, olive).
MentionText(E15, paul).
MentionText(E16, quinn).
MentionText(E17, rachel).
MentionText(E18, samuel).
MentionText(E19, teresa).
MentionText(E20, ursula).
MentionText(E21, victor).
MentionText(E22, wendy).
MentionText(E23, xavier).
MentionText(E24, yolanda).
MentionText(E25, zachary).
MentionText(E26, beatrice).
MentionText(E27, colin).
MentionText(E28, diana).
MentionText(E29, edward).
MentionText(E30, fiona).
MentionText(E31, george).
Target(ParentAt, E00).
Target(ParentAt, E01).
Target(ParentAt, E02).
Target(ParentAt, E03).
Target(ParentAt, E04).
Target(ParentAt, E05).
Target(ParentAt, E06).
Target(ParentAt, E07).
Target(ParentAt, E08).
Target(ParentAt, E09).
Target(ParentAt, E10).
Target(ParentAt, E11).
Target(ParentAt, E12).
Target(ParentAt, E13).
Target(ParentAt, E14).
Target(ParentAt, E15).
Target(ParentAt, E16).
Target(ParentAt, E17).
Target(ParentAt, E18).
Target(ParentAt, E19).
Target(ParentAt, E20).
Target(ParentAt, E21).
Target(ParentAt, E22).
Target(ParentAt, E23).
Target(ParentAt, E24).
Target(ParentAt, E25).
Target(ParentAt, E26).
Target(ParentAt, E27).
Target(ParentAt, E28).
Target(ParentAt, E29).
Target(ParentAt, E30).
Target(KnowsAt, E00).
Target(LikesAt, E00).
Target(KnowsAt, E01).
Target(LikesAt, E01).
Target(KnowsAt, E02).
Target(LikesAt, E02).
Target(KnowsAt, E03).
Target(LikesAt, E03).
Target(KnowsAt, E04).
Target(LikesAt, E04).
Target(KnowsAt, E05).
Target(LikesAt, E05).
Target(KnowsAt, E06).
Target(LikesAt, E06).
Target(KnowsAt, E07).
Target(LikesAt, E07).
Target(KnowsAt, E08).
Target(LikesAt, E08).
Target(KnowsAt, E09).
Target(LikesAt, E09).
Target(KnowsAt, E10).
Target(LikesAt, E10).
Target(KnowsAt, E11).
Target(LikesAt, E11).
Target(KnowsAt, E12).
Target(LikesAt, E12).
Target(KnowsAt, E13).
Target(LikesAt, E13).
Target(KnowsAt, E14).
Target(LikesAt, E14).
Target(KnowsAt, E15).
Target(LikesAt, E15).
ExpectedWindow(ParentAt, W1, W2).
DocText(D0000, parent_at_alice_bernard).
DocText(D0001, parent_at_bernard_carla).
DocText(D0002, parent_at_carla_derek).
DocText(D0003, parent_at_derek_elena).
DocText(D0004, parent_at_elena_frank).
DocText(D0005, parent_at_frank_grace).
DocText(D0006, parent_at_grace_henry).
DocText(D0007, parent_at_henry_irene).
DocText(D0008, parent_at_irene_jacob).
DocText(D0009, parent_at_jacob_karen).
DocText(D0010, parent_at_karen_leonard).
DocText(D0011, parent_at_leonard_mona).
DocText(D0012, parent_at_mona_nathan).
DocText(D0013, parent_at_nathan_olive).
DocText(D0014, parent_at_olive_paul).
DocText(D0015, parent_at_paul_quinn).
DocText(D0016, parent_at_quinn_rachel).
DocText(D0017, parent_at_rachel_samuel).
DocText(D0018, parent_at_samuel_teresa).
DocText(D0019, parent_at_teresa_ursula).
DocText(D0020, parent_at_ursula_victor).
DocText(D0021, parent_at_victor_wendy).
DocText(D0022, parent_at_wendy_xavier).
DocText(D0023, parent_at_xavier_yolanda).
DocText(D0024, parent_at_yolanda_zachary).
DocText(D0025, parent_at_zachary_beatrice).
DocText(D0026, parent_at_beatrice_colin).
DocText(D0027, parent_at_colin_diana).
DocText(D0028, parent_at_diana_edward).
DocText(D0029, parent_at_edward_fiona).
DocText(D0030, parent_at_fiona_george).
DocText(D0031, knows_at_alice_quinn).
DocText(D0032, knows_at_bernard_rachel).
DocText(D0033, knows_at_carla_samuel).
DocText(D0034, knows_at_derek_teresa).
DocText(D0035, knows_at_elena_ursula).
DocText(D0036, knows_at_frank_victor).
DocText(D0037, knows_at_grace_wendy).
DocText(D0038, knows_at_henry_xavier).
DocText(D0039, knows_at_irene_yolanda).
DocText(D0040, knows_at_jacob_zachary).
DocText(D0041, knows_at_karen_beatrice).
DocText(D0042, knows_at_leonard_colin).
DocText(D0043, knows_at_mona_diana).
DocText(D0044, knows_at_nathan_edward).
DocText(D0045, knows_at_olive_fiona).
DocText(D0046, knows_at_paul_george).
DocText(D0047, likes_at_alice_alice).
DocText(D0048, likes_at_alice_bernard).
DocText(D0049, likes_at_bernard_carla).
DocText(D0050, likes_at_bernard_derek).
DocText(D0051, likes_at_carla_elena).
DocText(D0052, likes_at_carla_frank).
DocText(D0053, likes_at_derek_grace).
DocText(D0054, likes_at_derek_henry).
DocText(D0055, likes_at_elena_irene).
DocText(D0056, likes_at_elena_jacob).
DocText(D0057, likes_at_frank_karen).
DocText(D0058, likes_at_frank_leonard).
DocText(D0059, likes_at_grace_mona).
DocText(D0060, likes_at_grace_nathan).
DocText(D0061, likes_at_henry_olive).
DocText(D0062, likes_at_henry_paul).
DocText(D0063, likes_at_irene_alice).
DocText(D0064, likes_at_irene_bernard).
DocText(D0065, likes_at_jacob_carla).
DocText(D0066, likes_at_jacob_derek).
DocText(D0067, likes_at_karen_elena).
DocText(D0068, likes_at_karen_frank).
DocText(D0069, likes_at_leonard_grace).
DocText(D0070, likes_at_leonard_henry).
DocText(D0071, likes_at_mona_irene).
DocText(D0072, likes_at_mona_jacob).
DocText(D0073, likes_at_nathan_karen).
DocText(D0074, likes_at_nathan_leonard).
DocText(D0075, likes_at_olive_mona).
DocText(D0076, likes_at_olive_nathan).
DocText(D0077, likes_at_paul_olive).
DocText(D0078, likes_at_paul_paul).
DocText(D0079, before).
DocText(D0080, before).
DocText(D0081, before).
DocText(D0082, before).
DocText(D0083, before).
DocText(D0084, before).
DocText(D0085, before).
DocText(D0086, before).
DocText(D0087, before).
DocText(D0088, before).
DocText(D0089, before).
DocText(D0090, before).
DocText(D0091, before).
DocText(D0092, before).
DocText(D0093, before).
DocText(D0094, before).
DocText(D0095, before).
DocText(D0096, before).
DocText(D0097, before).
DocText(D0098, before).
DocText(D0099, before).
DocText(D0100, before).
DocText(D0101, before).
DocText(D0102, before).
DocText(D0103, before).
DocText(D0104, before).
DocText(D0105, before).
DocText(D0106, before).
DocText(D0107, before).
DocText(D0108, before).
DocText(D0109, before).
DocText(D0110, source_rank).
DocText(D0111, source_rank).
DocText(D0112, source_rank).
DocText(D0113, source_rank).
DocText(D0114, source_rank).
DocText(D0115, rel_req).
DocText(D0116, rel_req).
DocText(D0117, rel_req).
DocText(D0118, importance).
DocText(D0119, importance).
DocText(D0120, importance).
DocText(D0121, likes_at_alice_bernard).
DocText(D0122, likes_at_alice_bernard).
DocText(D0123, likes_at_alice_bernard).
ParentAt(E00, E01, T00).
Prov(P0001).
ProvSrc(P0001, S1).
ProvRel(P0001, ParentAt).
ProvArg1(P0001, E00).
ProvArg2(P0001, E01).
ProvTime(P0001, T00).
ProvEnd(P0001, T01).
ParentAt(E01, E02, T01).
Prov(P0002).
ProvSrc(P0002, S2).
ProvRel(P0002, ParentAt).
ProvArg1(P0002, E01).
ProvArg2(P0002, E02).
ProvTime(P0002, T01).
ProvEnd(P0002, T02).
ParentAt(E02, E03, T02).
Prov(P0003).
ProvSrc(P0003, S3).
ProvRel(P0003, ParentAt).
ProvArg1(P0003, E02).
ProvArg2(P0003, E03).
ProvTime(P0003, T02).
ProvEnd(P0003, T03).
ParentAt(E03, E04, T03).
Prov(P0004).
ProvSrc(P0004, S1).
ProvRel(P0004, ParentAt).
ProvArg1(P0004, E03).
ProvArg2(P0004, E04).
ProvTime(P0004, T03).
ProvEnd(P0004, T04).
ParentAt(E04, E05, T04).
Prov(P0005).
ProvSrc(P0005, S2).
ProvRel(P0005, ParentAt).
ProvArg1(P0005, E04).
ProvArg2(P0005, E05).
ProvTime(P0005, T04).
ProvEnd(P0005, T05).
ParentAt(E05, E06, T05).
Prov(P0006).
ProvSrc(P0006, S3).
ProvRel(P0006, ParentAt).
ProvArg1(P0006, E05).
ProvArg2(P0006, E06).
ProvTime(P0006, T05).
ProvEnd(P0006, T06).
ParentAt(E06, E07, T06).
Prov(P0007).
ProvSrc(P0007, S1).
ProvRel(P0007, ParentAt).
ProvArg1(P0007, E06).
ProvArg2(P0007, E07).
ProvTime(P0007, T06).
ProvEnd(P0007, T07).
ParentAt(E07, E08, T07).
Prov(P0008).
ProvSrc(P0008, S2).
ProvRel(P0008, ParentAt).
ProvArg1(P0008, E07).
ProvArg2(P0008, E08).
ProvTime(P0008, T07).
ProvEnd(P0008, T08).
ParentAt(E08, E09, T08).
Prov(P0009).
ProvSrc(P0009, S3).
ProvRel(P0009, ParentAt).
ProvArg1(P0009, E08).
ProvArg2(P0009, E09).
ProvTime(P0009, T08).
ProvEnd(P0009, T09).
ParentAt(E09, E10, T09).
Prov(P0010).
ProvSrc(P0010, S1).
ProvRel(P0010, ParentAt).
ProvArg1(P0010, E09).
ProvArg2(P0010, E10).
ProvTime(P0010, T09).
ProvEnd(P0010, T10).
ParentAt(E10, E11, T10).
Prov(P0011).
ProvSrc(P0011, S2).
ProvRel(P0011, ParentAt).
ProvArg1(P0011, E10).
ProvArg2(P0011, E11).
ProvTime(P0011, T10).
ProvEnd(P0011, T11).
ParentAt(E11, E12, T11).
Prov(P0012).
ProvSrc(P0012, S3).
ProvRel(P0012, ParentAt).
ProvArg1(P0012, E11).
ProvArg2(P0012, E12).
ProvTime(P0012, T11).
ProvEnd(P0012, T12).
ParentAt(E12, E13, T12).
Prov(P0013).
ProvSrc(P0013, S1).
ProvRel(P0013, ParentAt).
ProvArg1(P0013, E12).
ProvArg2(P0013, E13).
ProvTime(P0013, T12).
ProvEnd(P0013, T13).
ParentAt(E13, E14, T13).
Prov(P0014).
ProvSrc(P0014, S2).
ProvRel(P0014, ParentAt).
ProvArg1(P0014, E13).
ProvArg2(P0014, E14).
ProvTime(P0014, T13).
ProvEnd(P0014, T14).
ParentAt(E14, E15, T14).
Prov(P0015).
ProvSrc(P0015, S3).
ProvRel(P0015, ParentAt).
ProvArg1(P0015, E14).
ProvArg2(P0015, E15).
ProvTime(P0015, T14).
ProvEnd(P0015, T15).
ParentAt(E15, E16, T15).
Prov(P0016).
ProvSrc(P0016, S1).
ProvRel(P0016, ParentAt).
ProvArg1(P0016, E15).
ProvArg2(P0016, E16).
ProvTime(P0016, T15).
ProvEnd(P0016, T16).
ParentAt(E16, E17, T16).
Prov(P0017).
ProvSrc(P0017, S2).
ProvRel(P0017, ParentAt).
ProvArg1(P0017, E16).
ProvArg2(P0017, E17).
ProvTime(P0017, T16).
ProvEnd(P0017, T17).
ParentAt(E17, E18, T17).
Prov(P0018).
ProvSrc(P0018, S3).
ProvRel(P0018, ParentAt).
ProvArg1(P0018, E17).
ProvArg2(P0018, E18).
ProvTime(P0018, T17).
ProvEnd(P0018, T18).
ParentAt(E18, E19, T18).
Prov(P0019).
ProvSrc(P0019, S1).
ProvRel(P0019, ParentAt).
ProvArg1(P0019, E18).
ProvArg2(P0019, E19).
ProvTime(P0019, T18).
ProvEnd(P0019, T19).
ParentAt(E19, E20, T19).
Prov(P0020).
ProvSrc(P0020, S2).
ProvRel(P0020, ParentAt).
ProvArg1(P0020, E19).
ProvArg2(P0020, E20).
ProvTime(P0020, T19).
ProvEnd(P0020, T20).
ParentAt(E20, E21, T20).
Prov(P0021).
ProvSrc(P0021, S3).
ProvRel(P0021, ParentAt).
ProvArg1(P0021, E20).
ProvArg2(P0021, E21).
ProvTime(P0021, T20).
ProvEnd(P0021, T21).
ParentAt(E21, E22, T21).
Prov(P0022).
ProvSrc(P0022, S1).
ProvRel(P0022, ParentAt).
ProvArg1(P0022, E21).
ProvArg2(P0022, E22).
ProvTime(P0022, T21).
ProvEnd(P0022, T22).
ParentAt(E22, E23, T22).
Prov(P0023).
ProvSrc(P0023, S2).
ProvRel(P0023, ParentAt).
ProvArg1(P0023, E22).
ProvArg2(P0023, E23).
ProvTime(P0023, T22).
ProvEnd(P0023, T23).
ParentAt(E23, E24, T23).
Prov(P0024).
ProvSrc(P0024, S3).
ProvRel(P0024, ParentAt).
ProvArg1(P0024, E23).
ProvArg2(P0024, E24).
ProvTime(P0024, T23).
ProvEnd(P0024, T24).
ParentAt(E24, E25, T24).
Prov(P0025).
ProvSrc(P0025, S1).
ProvRel(P0025, ParentAt).
ProvArg1(P0025, E24).
ProvArg2(P0025, E25).
ProvTime(P0025, T24).
ProvEnd(P0025, T25).
ParentAt(E25, E26, T25).
Prov(P0026).
ProvSrc(P0026, S2).
ProvRel(P0026, ParentAt).
ProvArg1(P0026, E25).
ProvArg2(P0026, E26).
ProvTime(P0026, T25).
ProvEnd(P0026, T26).
ParentAt(E26, E27, T26).
Prov(P0027).
ProvSrc(P0027, S3).
ProvRel(P0027, ParentAt).
ProvArg1(P0027, E26).
ProvArg2(P0027, E27).
ProvTime(P0027, T26).
ProvEnd(P0027, T27).
ParentAt(E27, E28, T27).
Prov(P0028).
ProvSrc(P0028, S1).
ProvRel(P0028, ParentAt).
ProvArg1(P0028, E27).
ProvArg2(P0028, E28).
ProvTime(P0028, T27).
ProvEnd(P0028, T28).
ParentAt(E28, E29, T28).
Prov(P0029).
ProvSrc(P0029, S2).
ProvRel(P0029, ParentAt).
ProvArg1(P0029, E28).
ProvArg2(P0029, E29).
ProvTime(P0029, T28).
ProvEnd(P0029, T29).
ParentAt(E29, E30, T29).
Prov(P0030).
ProvSrc(P0030, S3).
ProvRel(P0030, ParentAt).
ProvArg1(P0030, E29).
ProvArg2(P0030, E30).
ProvTime(P0030, T29).
ProvEnd(P0030, T30).
ParentAt(E30, E31, T30).
Prov(P0031).
ProvSrc(P0031, S1).
ProvRel(P0031, ParentAt).
ProvArg1(P0031, E30).
ProvArg2(P0031, E31).
ProvTime(P0031, T30).
ProvEnd(P0031, T31).
KnowsAt(E00, E16, T01).
Prov(P0032).
ProvSrc(P0032, S1).
ProvRel(P0032, KnowsAt).
ProvArg1(P0032, E00).
ProvArg2(P0032, E16).
ProvTime(P0032, T01).
KnowsAt(E01, E17, T02).
Prov(P0033).
ProvSrc(P0033, S2).
ProvRel(P0033, KnowsAt).
ProvArg1(P0033, E01).
ProvArg2(P0033, E17).
ProvTime(P0033, T02).
KnowsAt(E02, E18, T03).
Prov(P0034).
ProvSrc(P0034, S3).
ProvRel(P0034, KnowsAt).
ProvArg1(P0034, E02).
ProvArg2(P0034, E18).
ProvTime(P0034, T03).
KnowsAt(E03, E19, T04).
Prov(P0035).
ProvSrc(P0035, S1).
ProvRel(P0035, KnowsAt).
ProvArg1(P0035, E03).
ProvArg2(P0035, E19).
ProvTime(P0035, T04).
KnowsAt(E04, E20, T05).
Prov(P0036).
ProvSrc(P0036, S2).
ProvRel(P0036, KnowsAt).
ProvArg1(P0036, E04).
ProvArg2(P0036, E20).
ProvTime(P0036, T05).
KnowsAt(E05, E21, T06).
Prov(P0037).
ProvSrc(P0037, S3).
ProvRel(P0037, KnowsAt).
ProvArg1(P0037, E05).
ProvArg2(P0037, E21).
ProvTime(P0037, T06).
KnowsAt(E06, E22, T07).
Prov(P0038).
ProvSrc(P0038, S1).
ProvRel(P0038, KnowsAt).
ProvArg1(P0038, E06).
ProvArg2(P0038, E22).
ProvTime(P0038, T07).
KnowsAt(E07, E23, T08).
Prov(P0039).
ProvSrc(P0039, S2).
ProvRel(P0039, KnowsAt).
ProvArg1(P0039, E07).
ProvArg2(P0039, E23).
ProvTime(P0039, T08).
KnowsAt(E08, E24, T09).
Prov(P0040).
ProvSrc(P0040, S3).
ProvRel(P0040, KnowsAt).
ProvArg1(P0040, E08).
ProvArg2(P0040, E24).
ProvTime(P0040, T09).
KnowsAt(E09, E25, T10).
Prov(P0041).
ProvSrc(P0041, S1).
ProvRel(P0041, KnowsAt).
ProvArg1(P0041, E09).
ProvArg2(P0041, E25).
ProvTime(P0041, T10).
KnowsAt(E10, E26, T11).
Prov(P0042).
ProvSrc(P0042, S2).
ProvRel(P0042, KnowsAt).
ProvArg1(P0042, E10).
ProvArg2(P0042, E26).
ProvTime(P0042, T11).
KnowsAt(E11, E27, T12).
Prov(P0043).
ProvSrc(P0043, S3).
ProvRel(P0043, KnowsAt).
ProvArg1(P0043, E11).
ProvArg2(P0043, E27).
ProvTime(P0043, T12).
KnowsAt(E12, E28, T13).
Prov(P0044).
ProvSrc(P0044, S1).
ProvRel(P0044, KnowsAt).
ProvArg1(P0044, E12).
ProvArg2(P0044, E28).
ProvTime(P0044, T13).
KnowsAt(E13, E29, T14).
Prov(P0045).
ProvSrc(P0045, S2).
ProvRel(P0045, KnowsAt).
ProvArg1(P0045, E13).
ProvArg2(P0045, E29).
ProvTime(P0045, T14).
KnowsAt(E14, E30, T15).
Prov(P0046).
ProvSrc(P0046, S3).
ProvRel(P0046, KnowsAt).
ProvArg1(P0046, E14).
ProvArg2(P0046, E30).
ProvTime(P0046, T15).
KnowsAt(E15, E31, T16).
Prov(P0047).
ProvSrc(P0047, S1).
ProvRel(P0047, KnowsAt).
ProvArg1(P0047, E15).
ProvArg2(P0047, E31).
ProvTime(P0047, T16).
LikesAt(E00, E00, T20).
Prov(P0048).
ProvSrc(P0048, S1).
ProvRel(P0048, LikesAt).
ProvArg1(P0048, E00).
ProvArg2(P0048, E00).
ProvTime(P0048, T20).
LikesAt(E00, E01, T20).
Prov(P0049).
ProvSrc(P0049, S1).
ProvRel(P0049, LikesAt).
ProvArg1(P0049, E00).
ProvArg2(P0049, E01).
ProvTime(P0049, T20).
LikesAt(E01, E02, T21).
Prov(P0050).
ProvSrc(P0050, S2).
ProvRel(P0050, LikesAt).
ProvArg1(P0050, E01).
ProvArg2(P0050, E02).
ProvTime(P0050, T21).
LikesAt(E01, E03, T21).
Prov(P0051).
ProvSrc(P0051, S2).
ProvRel(P0051, LikesAt).
ProvArg1(P0051, E01).
ProvArg2(P0051, E03).
ProvTime(P0051, T21).
LikesAt(E02, E04, T22).
Prov(P0052).
ProvSrc(P0052, S3).
ProvRel(P0052, LikesAt).
ProvArg1(P0052, E02).
ProvArg2(P0052, E04).
ProvTime(P0052, T22).
LikesAt(E02, E05, T22).
Prov(P0053).
ProvSrc(P0053, S3).
ProvRel(P0053, LikesAt).
ProvArg1(P0053, E02).
ProvArg2(P0053, E05).
ProvTime(P0053, T22).
LikesAt(E03, E06, T23).
Prov(P0054).
ProvSrc(P0054, S1).
ProvRel(P0054, LikesAt).
ProvArg1(P0054, E03).
ProvArg2(P0054, E06).
ProvTime(P0054, T23).
LikesAt(E03, E07, T23).
Prov(P0055).
ProvSrc(P0055, S1).
ProvRel(P0055, LikesAt).
ProvArg1(P0055, E03).
ProvArg2(P0055, E07).
ProvTime(P0055, T23).
LikesAt(E04, E08, T24).
Prov(P0056).
ProvSrc(P0056, S2).
ProvRel(P0056, LikesAt).
ProvArg1(P0056, E04).
ProvArg2(P0056, E08).
ProvTime(P0056, T24).
LikesAt(E04, E09, T24).
Prov(P0057).
ProvSrc(P0057, S2).
ProvRel(P0057, LikesAt).
ProvArg1(P0057, E04).
ProvArg2(P0057, E09).
ProvTime(P0057, T24).
LikesAt(E05, E10, T25).
Prov(P0058).
ProvSrc(P0058, S3).
ProvRel(P0058, LikesAt).
ProvArg1(P0058, E05).
ProvArg2(P0058, E10).
ProvTime(P0058, T25).
LikesAt(E05, E11, T25).
Prov(P0059).
ProvSrc(P0059, S3).
ProvRel(P0059, LikesAt).
ProvArg1(P0059, E05).
ProvArg2(P0059, E11).
ProvTime(P0059, T25).
LikesAt(E06, E12, T26).
Prov(P0060).
ProvSrc(P0060, S1).
ProvRel(P0060, LikesAt).
ProvArg1(P0060, E06).
ProvArg2(P0060, E12).
ProvTime(P0060, T26).
LikesAt(E06, E13, T26).
Prov(P0061).
ProvSrc(P0061, S1).
ProvRel(P0061, LikesAt).
ProvArg1(P0061, E06).
ProvArg2(P0061, E13).
ProvTime(P0061, T26).
LikesAt(E07, E14, T27).
Prov(P0062).
ProvSrc(P0062, S2).
ProvRel(P0062, LikesAt).
ProvArg1(P0062, E07).
ProvArg2(P0062, E14).
ProvTime(P0062, T27).
LikesAt(E07, E15, T27).
Prov(P0063).
ProvSrc(P0063, S2).
ProvRel(P0063, LikesAt).
ProvArg1(P0063, E07).
ProvArg2(P0063, E15).
ProvTime(P0063, T27).
LikesAt(E08, E00, T28).
Prov(P0064).
ProvSrc(P0064, S3).
ProvRel(P0064, LikesAt).
ProvArg1(P0064, E08).
ProvArg2(P0064, E00).
ProvTime(P0064, T28).
LikesAt(E08, E01, T28).
Prov(P0065).
ProvSrc(P0065, S3).
ProvRel(P0065, LikesAt).
ProvArg1(P0065, E08).
ProvArg2(P0065, E01).
ProvTime(P0065, T28).
LikesAt(E09, E02, T29).
Prov(P0066).
ProvSrc(P0066, S1).
ProvRel(P0066, LikesAt).
ProvArg1(P0066, E09).
ProvArg2(P0066, E02).
ProvTime(P0066, T29).
LikesAt(E09, E03, T29).
Prov(P0067).
ProvSrc(P0067, S1).
ProvRel(P0067, LikesAt).
ProvArg1(P0067, E09).
ProvArg2(P0067, E03).
ProvTime(P0067, T29).
LikesAt(E10, E04, T30).
Prov(P0068).
ProvSrc(P0068, S2).
ProvRel(P0068, LikesAt).
ProvArg1(P0068, E10).
ProvArg2(P0068, E04).
ProvTime(P0068, T30).
LikesAt(E10, E05, T30).
Prov(P0069).
ProvSrc(P0069, S2).
ProvRel(P0069, LikesAt).
ProvArg1(P0069, E10).
ProvArg2(P0069, E05).
ProvTime(P0069, T30).
LikesAt(E11, E06, T31).
Prov(P0070).
ProvSrc(P0070, S3).
ProvRel(P0070, LikesAt).
ProvArg1(P0070, E11).
ProvArg2(P0070, E06).
ProvTime(P0070, T31).
LikesAt(E11, E07, T31).
Prov(P0071).
ProvSrc(P0071, S3).
ProvRel(P0071, LikesAt).
ProvArg1(P0071, E11).
ProvArg2(P0071, E07).
ProvTime(P0071, T31).
LikesAt(E12, E08, T00).
Prov(P0072).
ProvSrc(P0072, S1).
ProvRel(P0072, LikesAt).
ProvArg1(P0072, E12).
ProvArg2(P0072, E08).
ProvTime(P0072, T00).
LikesAt(E12, E09, T00).
Prov(P0073).
ProvSrc(P0073, S1).
ProvRel(P0073, LikesAt).
ProvArg1(P0073, E12).
ProvArg2(P0073, E09).
ProvTime(P0073, T00).
LikesAt(E13, E10, T01).
Prov(P0074).
ProvSrc(P0074, S2).
ProvRel(P0074, LikesAt).
ProvArg1(P0074, E13).
ProvArg2(P0074, E10).
ProvTime(P0074, T01).
LikesAt(E13, E11, T01).
Prov(P0075).
ProvSrc(P0075, S2).
ProvRel(P0075, LikesAt).
ProvArg1(P0075, E13).
ProvArg2(P0075, E11).
ProvTime(P0075, T01).
LikesAt(E14, E12, T02).
Prov(P0076).
ProvSrc(P0076, S3).
ProvRel(P0076, LikesAt).
ProvArg1(P0076, E14).
ProvArg2(P0076, E12).
ProvTime(P0076, T02).
LikesAt(E14, E13, T02).
Prov(P0077).
ProvSrc(P0077, S3).
ProvRel(P0077, LikesAt).
ProvArg1(P0077, E14).
ProvArg2(P0077, E13).
ProvTime(P0077, T02).
LikesAt(E15, E14, T03).
Prov(P0078).
ProvSrc(P0078, S1).
ProvRel(P0078, LikesAt).
ProvArg1(P0078, E15).
ProvArg2(P0078, E14).
ProvTime(P0078, T03).
LikesAt(E15, E15, T03).
Prov(P0079).
ProvSrc(P0079, S1).
ProvRel(P0079, LikesAt).
ProvArg1(P0079, E15).
ProvArg2(P0079, E15).
ProvTime(P0079, T03).
Before(T00, T01).
Prov(P0080).
ProvRel(P0080, Before).
ProvArg1(P0080, T00).
ProvArg2(P0080, T01).
Before(T01, T02).
Prov(P0081).
ProvRel(P0081, Before).
ProvArg1(P0081, T01).
ProvArg2(P0081, T02).
Before(T02, T03).
Prov(P0082).
ProvRel(P0082, Before).
ProvArg1(P0082, T02).
ProvArg2(P0082, T03).
Before(T03, T04).
Prov(P0083).
ProvRel(P0083, Before).
ProvArg1(P0083, T03).
ProvArg2(P0083, T04).
Before(T04, T05).
Prov(P0084).
ProvRel(P0084, Before).
ProvArg1(P0084, T04).
ProvArg2(P0084, T05).
Before(T05, T06).
Prov(P0085).
ProvRel(P0085, Before).
ProvArg1(P0085, T05).
ProvArg2(P0085, T06).
Before(T06, T07).
Prov(P0086).
ProvRel(P0086, Before).
ProvArg1(P0086, T06).
ProvArg2(P0086, T07).
Before(T07, T08).
Prov(P0087).
ProvRel(P0087, Before).
ProvArg1(P0087, T07).
ProvArg2(P0087, T08).
Before(T08, T09).
Prov(P0088).
ProvRel(P0088, Before).
ProvArg1(P0088, T08).
ProvArg2(P0088, T09).
Before(T09, T10).
Prov(P0089).
ProvRel(P0089, Before).
ProvArg1(P0089, T09).
ProvArg2(P0089, T10).
Before(T10, T11).
Prov(P0090).
ProvRel(P0090, Before).
ProvArg1(P0090, T10).
ProvArg2(P0090, T11).
Before(T11, T12).
Prov(P0091).
ProvRel(P0091, Before).
ProvArg1(P0091, T11).
ProvArg2(P0091, T12).
Before(T12, T13).
Prov(P0092).
ProvRel(P0092, Before).
ProvArg1(P0092, T12).
ProvArg2(P0092, T13).
Before(T13, T14).
Prov(P0093).
ProvRel(P0093, Before).
ProvArg1(P0093, T13).
ProvArg2(P0093, T14).
Before(T14, T15).
Prov(P0094).
ProvRel(P0094, Before).
ProvArg1(P0094, T14).
ProvArg2(P0094, T15).
Before(T15, T16).
Prov(P0095).
ProvRel(P0095, Before).
ProvArg1(P0095, T15).
ProvArg2(P0095, T16).
Before(T16, T17).
Prov(P0096).
ProvRel(P0096, Before).
ProvArg1(P0096, T16).
ProvArg2(P0096, T17).
Before(T17, T18).
Prov(P0097).
ProvRel(P0097, Before).
ProvArg1(P0097, T17).
ProvArg2(P0097, T18).
Before(T18, T19).
Prov(P0098).
ProvRel(P0098, Before).
ProvArg1(P0098, T18).
ProvArg2(P0098, T19).
Before(T19, T20).
Prov(P0099).
ProvRel(P0099, Before).
ProvArg1(P0099, T19).
ProvArg2(P0099, T20).
Before(T20, T21).
Prov(P0100).
ProvRel(P0100, Before).
ProvArg1(P0100, T20).
ProvArg2(P0100, T21).
Before(T21, T22).
Prov(P0101).
ProvRel(P0101, Before).
ProvArg1(P0101, T21).
ProvArg2(P0101, T22).
Before(T22, T23).
Prov(P0102).
ProvRel(P0102, Before).
ProvArg1(P0102, T22).
ProvArg2(P0102, T23).
Before(T23, T24).
Prov(P0103).
ProvRel(P0103, Before).
ProvArg1(P0103, T23).
ProvArg2(P0103, T24).
Before(T24, T25).
Prov(P0104).
ProvRel(P0104, Before).
ProvArg1(P0104, T24).
ProvArg2(P0104, T25).
Before(T25, T26).
Prov(P0105).
ProvRel(P0105, Before).
ProvArg1(P0105, T25).
ProvArg2(P0105, T26).
Before(T26, T27).
Prov(P0106).
ProvRel(P0106, Before).
ProvArg1(P0106, T26).
ProvArg2(P0106, T27).
Before(T27, T28).
Prov(P0107).
ProvRel(P0107, Before).
ProvArg1(P0107, T27).
ProvArg2(P0107, T28).
Before(T28, T29).
Prov(P0108).
ProvRel(P0108, Before).
ProvArg1(P0108, T28).
ProvArg2(P0108, T29).
Before(T29, T30).
Prov(P0109).
ProvRel(P0109, Before).
ProvArg1(P0109, T29).
ProvArg2(P0109, T30).
Before(T30, T31).
Prov(P0110).
ProvRel(P0110, Before).
ProvArg1(P0110, T30).
ProvArg2(P0110, T31).
SourceRank(S1, L1).
Prov(P0111).
ProvRel(P0111, SourceRank).
ProvArg1(P0111, S1).
ProvArg2(P0111, L1).
SourceRank(S2, L2).
Prov(P0112).
ProvRel(P0112, SourceRank).
ProvArg1(P0112, S2).
ProvArg2(P0112, L2).
SourceRank(S3, L2).
Prov(P0113).
ProvRel(P0113, SourceRank).
ProvArg1(P0113, S3).
ProvArg2(P0113, L2).
SourceRank(S4, L3).
Prov(P0114).
ProvRel(P0114, SourceRank).
ProvArg1(P0114, S4).
ProvArg2(P0114, L3).
SourceRank(S5, L5).
Prov(P0115).
ProvRel(P0115, SourceRank).
ProvArg1(P0115, S5).
ProvArg2(P0115, L5).
RelReq(ParentAt, L3).
Prov(P0116).
ProvRel(P0116, RelReq).
ProvArg1(P0116, ParentAt).
ProvArg2(P0116, L3).
RelReq(KnowsAt, L3).
Prov(P0117).
ProvRel(P0117, RelReq).
ProvArg1(P0117, KnowsAt).
ProvArg2(P0117, L3).
RelReq(LikesAt, L3).
Prov(P0118).
ProvRel(P0118, RelReq).
ProvArg1(P0118, LikesAt).
ProvArg2(P0118, L3).
Importance(ParentAt, L1).
Prov(P0119).
ProvRel(P0119, Importance).
ProvArg1(P0119, ParentAt).
ProvArg2(P0119, L1).
Importance(KnowsAt, L2).
Prov(P0120).
ProvRel(P0120, Importance).
ProvArg1(P0120, KnowsAt).
ProvArg2(P0120, L2).
Importance(LikesAt, L4).
Prov(P0121).
ProvRel(P0121, Importance).
ProvArg1(P0121, LikesAt).
ProvArg2(P0121, L4).
LikesAt(E00, E01, T20).
Prov(P0122).
ProvSrc(P0122, S1).
ProvRel(P0122, LikesAt).
ProvArg1(P0122, E00).
ProvArg2(P0122, E01).
ProvTime(P0122, T20).
LikesAt(E00, E01, T20).
Prov(P0123).
ProvSrc(P0123, S1).
ProvRel(P0123, LikesAt).
ProvArg1(P0123, E00).
ProvArg2(P0123, E01).
ProvTime(P0123, T20).
LikesAt(E00, E01, T20).
Prov(P0124).
ProvSrc(P0124, S1).
ProvRel(P0124, LikesAt).
ProvArg1(P0124, E00).
ProvArg2(P0124, E01).
ProvTime(P0124, T20).
