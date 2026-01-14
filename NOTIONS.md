##Engine

- engine property should have default value - first PrologEngine instance -  prevent mess when there is only one
- propererty represents prolog variable should be read only , but this is not critical , enough warning


##Planning for Phase 4
- cancel() should stop execution immidiatly, emit completed(true)
- for progress - we can ad to PrologQuery property 'notifyAll' default false, when true completed(false) emited also when execute(true) called. So we can count found solutions in progress