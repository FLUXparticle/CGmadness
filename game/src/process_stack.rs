use crate::process::Process;

pub enum StackAction<P> {
    Push(P),
    Pop,
    Set(P),
    Flush(P),
}

pub trait StackEntry: Process + Sized {
    fn start(&mut self, previous: Option<&Self>, pushed: bool);
    fn stop(&mut self);
    fn suspend(&mut self);
    fn resume(&mut self);
    fn next_action() -> Option<StackAction<Self>>;
}

pub struct ProcessStack<P> {
    processes: Vec<P>,
}

impl<P: StackEntry> ProcessStack<P> {
    pub fn new(mut first: P) -> Self {
        first.start(None, false);
        Self {
            processes: vec![first],
        }
    }

    fn top(&mut self) -> &mut P {
        self.processes.last_mut().expect("stack always has a base")
    }

    fn apply(&mut self, action: StackAction<P>) {
        match action {
            StackAction::Push(mut next) => {
                self.top().suspend();
                next.start(Some(self.top()), true);
                self.processes.push(next);
            }
            StackAction::Pop => {
                if self.processes.len() == 1 {
                    eprintln!("Cannot pop the base process");
                    return;
                }
                self.processes.pop().unwrap().stop();
                self.top().resume();
            }
            StackAction::Set(mut next) => {
                self.top().stop();
                next.start(Some(self.top()), false);
                *self.top() = next;
            }
            StackAction::Flush(mut next) => {
                for process in self.processes.iter_mut().rev() {
                    process.stop();
                }
                // Game and Editor use the old base as their return destination.
                next.start(self.processes.first(), false);
                self.processes.clear();
                self.processes.push(next);
            }
        }
    }
}

impl<P: StackEntry> Process for ProcessStack<P> {
    fn update(&mut self, dt: f32) {
        for process in &mut self.processes {
            process.update(dt);
        }
        // Each callback may request another transition, including start().
        while let Some(action) = P::next_action() {
            self.apply(action);
        }
    }

    fn pre_display(&mut self) {
        for process in &mut self.processes {
            process.pre_display();
        }
    }

    fn draw(&self) {
        for process in &self.processes {
            process.draw();
        }
    }

    fn draw_hud(&mut self, width: f32, height: f32) {
        self.top().draw_hud(width, height);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::{cell::RefCell, collections::VecDeque};

    struct Entry(&'static str);

    thread_local! {
        static LOG: RefCell<Vec<String>> = const { RefCell::new(Vec::new()) };
        static TASKS: RefCell<VecDeque<StackAction<Entry>>> = const { RefCell::new(VecDeque::new()) };
    }

    fn log(message: String) {
        LOG.with_borrow_mut(|entries| entries.push(message));
    }

    fn check(expected: &[&str]) {
        assert_eq!(LOG.take(), expected);
    }

    impl Process for Entry {
        fn update(&mut self, _: f32) {
            log(format!("update {}", self.0))
        }
        fn pre_display(&mut self) {
            log(format!("pre {}", self.0))
        }
        fn draw(&self) {
            log(format!("draw {}", self.0))
        }
        fn draw_hud(&mut self, w: f32, h: f32) {
            log(format!("hud {} {w} {h}", self.0))
        }
    }

    impl StackEntry for Entry {
        fn start(&mut self, previous: Option<&Self>, pushed: bool) {
            log(format!(
                "start {} from {} {pushed}",
                self.0,
                previous.map_or("-", |p| p.0)
            ));
            if self.0 == "main" {
                TASKS.with_borrow_mut(|q| q.push_back(StackAction::Push(Entry("menu"))));
            }
        }
        fn stop(&mut self) {
            log(format!("stop {}", self.0))
        }
        fn suspend(&mut self) {
            log(format!("suspend {}", self.0))
        }
        fn resume(&mut self) {
            log(format!("resume {}", self.0))
        }
        fn next_action() -> Option<StackAction<Self>> {
            TASKS.with_borrow_mut(VecDeque::pop_front)
        }
    }

    #[test]
    fn start_queues_menu_and_only_top_draws_hud() {
        let mut stack = ProcessStack::new(Entry("main"));
        stack.update(0.016);
        check(&[
            "start main from - false",
            "update main",
            "suspend main",
            "start menu from main true",
        ]);
        stack.update(0.016);
        stack.pre_display();
        stack.draw();
        stack.draw_hud(2.0, 1.0);
        check(&[
            "update main",
            "update menu",
            "pre main",
            "pre menu",
            "draw main",
            "draw menu",
            "hud menu 2 1",
        ]);
    }

    #[test]
    fn pop_protects_base_and_set_preserves_return_target() {
        let mut stack = ProcessStack::new(Entry("race"));
        stack.apply(StackAction::Pop);
        stack.apply(StackAction::Push(Entry("pause")));
        stack.apply(StackAction::Set(Entry("help")));
        stack.apply(StackAction::Pop);
        check(&[
            "start race from - false",
            "suspend race",
            "start pause from race true",
            "stop pause",
            "start help from pause false",
            "stop help",
            "resume race",
        ]);
    }

    #[test]
    fn flush_preserves_old_base_and_drains_follow_up_requests() {
        let mut stack = ProcessStack::new(Entry("choose"));
        TASKS.with_borrow_mut(|q| {
            q.extend([
                StackAction::Push(Entry("level")),
                StackAction::Flush(Entry("main")),
            ])
        });
        stack.update(0.016);
        check(&[
            "start choose from - false",
            "update choose",
            "suspend choose",
            "start level from choose true",
            "stop level",
            "stop choose",
            "start main from choose false",
            "suspend main",
            "start menu from main true",
        ]);
    }
}
