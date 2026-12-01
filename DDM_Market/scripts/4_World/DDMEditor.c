class DDMEditorDraft {
 PlayerBase Player;
 string Owner;
 vector Position;
 vector Direction;
 int CapturedAt;
 int Due;
 int Until;
 string Id;
 int Revision;
 ref DDMTrader Candidate;
};

class DDM_TraderMale extends SurvivorBase {
 override bool CanReleaseAttachment(EntityAI attachment) { return false; }
 override bool CanDisplayAttachmentSlot(int slot_id) { return false; }
};

class DDM_TraderFemale extends DDM_TraderMale {};
