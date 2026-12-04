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
    loading: bool,
}

impl Session {
    fn actions(self) -> ActionList {
        let mut result = ActionList {
            ids: [NONE; 6],
            count: 0,
            loading: self.loading,
        };
        if self.ready {
            for (action, available) in [
                (Action::Shutdown, self.shutdown),
                (Action::Restart, self.restart),
                (Action::Suspend, self.suspend),
                (Action::Hibernate, self.hibernate),
                (Action::Lock, self.lock),
                (Action::Logout, self.logout),
            ] {
                if available {
                    result.ids[usize::from(result.count)] = action as u8;
                    result.count += 1;
                }
            }
        }
        result
    }
}

#[no_mangle]
pub extern "C" fn power_actions(session: Session) -> ActionList {
    session.actions()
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
            let list = power_actions(session);
            let expected: Vec<u8> = (0..6).filter(|&id| enabled(id)).collect();
            assert_eq!(&list.ids[..usize::from(list.count)], expected);
        }
    }

    #[test]
    fn loading_and_error_have_no_actions() {
        for loading in [true, false] {
            let list = power_actions(Session {
                loading,
                shutdown: true,
                ..Session::default()
            });
            assert_eq!(list.count, 0);
            assert_eq!(list.loading, loading);
        }
    }
}
