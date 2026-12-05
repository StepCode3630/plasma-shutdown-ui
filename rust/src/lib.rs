//! Session policy. The C ABI is mirrored in src/powercore.h.
#[repr(u8)]
#[derive(Clone, Copy)]
enum Action {
    Shutdown = 0,
    Restart,
    Suspend,
    Hibernate,
    Lock,
    Logout,
}

#[derive(Clone, Copy, Default)]
#[repr(C)]
pub struct Session {
    ready: bool,
    loading: bool,
    shutdown: bool,
    restart: bool,
    suspend: bool,
    hibernate: bool,
    lock: bool,
    logout: bool,
}

const NONE: u8 = u8::MAX;

#[repr(C)]
pub struct ActionList {
    ids: [u8; 6],
    count: u8,
    selected: u8,
    loading: bool,
}

impl Session {
    fn actions(self, preview: bool, previous: u8) -> ActionList {
        let mut result = ActionList {
            ids: [NONE; 6],
            count: 0,
            selected: NONE,
            loading: !preview && self.loading,
        };
        if preview || self.ready {
            for (action, available) in [
                (Action::Shutdown, self.shutdown),
                (Action::Restart, self.restart),
                (Action::Suspend, self.suspend),
                (Action::Hibernate, self.hibernate),
                (Action::Lock, self.lock),
                (Action::Logout, self.logout),
            ] {
                if preview || available {
                    result.ids[usize::from(result.count)] = action as u8;
                    result.count += 1;
                    if action as u8 == previous {
                        result.selected = previous;
                    }
                }
            }
        }
        result
    }
}

#[no_mangle]
pub extern "C" fn power_actions(
    session: Session,
    preview: bool,
    previous: u8,
    select_default: bool,
) -> ActionList {
    let preferred = if select_default {
        Action::Shutdown as u8
    } else {
        previous
    };
    session.actions(preview, preferred)
}

/// Returns NONE for preview, a stale selection or an unavailable session.
#[no_mangle]
pub extern "C" fn power_confirm(session: Session, preview: bool, requested: u8) -> u8 {
    if preview {
        return NONE;
    }
    session.actions(false, requested).selected
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn capabilities_filter_actions_in_display_order() {
        for mask in 0..64 {
            let enabled = |index: u8| mask & (1 << index) != 0;
            let session = Session {
                ready: true,
                loading: false,
                shutdown: enabled(0),
                restart: enabled(1),
                suspend: enabled(2),
                hibernate: enabled(3),
                lock: enabled(4),
                logout: enabled(5),
            };
            let list = power_actions(session, false, NONE, true);
            let expected: Vec<u8> = (0..6).filter(|&id| enabled(id)).collect();
            assert_eq!(&list.ids[..usize::from(list.count)], expected);
            assert_eq!(list.selected, if enabled(0) { 0 } else { NONE });
        }
    }

    #[test]
    fn preview_shows_every_choice_and_never_dispatches() {
        let session = Session::default();
        for id in 0..6 {
            let list = power_actions(session, true, id, false);
            assert_eq!(list.count, 6);
            assert_eq!(list.selected, id);
            assert_eq!(power_confirm(session, true, id), NONE);
        }
        assert_eq!(power_actions(session, true, NONE, true).selected, 0);
    }

    #[test]
    fn selection_and_confirmation_require_current_capability() {
        let session = Session {
            ready: true,
            hibernate: true,
            ..Session::default()
        };
        let id = Action::Hibernate as u8;
        assert_eq!(power_confirm(session, false, id), id);
        assert_eq!(power_actions(session, false, id, false).selected, id);
        let changed = Session {
            hibernate: false,
            ..session
        };
        assert_eq!(power_actions(changed, false, id, false).selected, NONE);
        assert_eq!(power_confirm(changed, false, id), NONE);
        assert_eq!(power_confirm(session, false, NONE), NONE);
        assert_eq!(power_confirm(session, false, 99), NONE);
        assert_eq!(power_confirm(session, true, id), NONE);
    }

    #[test]
    fn loading_and_error_have_no_actions() {
        for loading in [true, false] {
            let list = power_actions(
                Session {
                    loading,
                    shutdown: true,
                    ..Session::default()
                },
                false,
                NONE,
                true,
            );
            assert_eq!(list.count, 0);
            assert_eq!(list.selected, NONE);
            assert_eq!(list.loading, loading);
        }
    }
}
