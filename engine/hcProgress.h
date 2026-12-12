#ifndef HCPROGRESS_H
#define HCPROGRESS_H

/*!	\file
 * 	\brief hcProgress: what a long computation tells the thread that waits for it, and how it is asked to stop
 *
 * 	The PFSS computation (HelioMagfield::batchRotationComputing()) runs on a thread of its own and reports here;
 * 	scene 2 and the program's \c --compute read it for their progress bars. Header only, the standard library only.
 */

#include <algorithm>
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>

/*!	\brief the progress of a run made of steps, written by the threads that work and read by one that shows it
 *
 * 	**A run** is started with the number of steps planned (start()) and ended with finish(). In between each step is
 * 	begun with what it does (begin()) and reports how far it is, 0 to 1, with a line of detail if it has one (set());
 * 	a planned step that turns out to need no work is skipped (skip()). A run that begins more steps than planned has
 * 	its plan grown: \c step never exceeds \c steps.
 *
 * 	**Stopping.** requestStop() only raises a flag: the computation asks stopRequested() where it can leave off - the
 * 	solver between sweeps, the mapping between field lines - and returns early. The flag stays up until
 * 	clearStopRequest(), which whoever starts the next computation calls *before* starting it: start() leaves the flag
 * 	alone, so that a stop asked while the computation's thread is still getting going is not lost.
 *
 * 	**Thread-safe**: every member may be called from any thread at any time. set() from several threads at once keeps
 * 	the largest fraction, so a step's bar never runs backwards. Neither copied nor moved: the threads share one.
 */
class hcProgress{
public:

	/*!	\brief the progress at one moment, as snapshot() copies it	*/
	struct Snapshot{
		bool running		= false;	/*!< \brief between start() and finish()							*/
		unsigned step		= 0;		/*!< \brief the step begun last, from 1; 0 before the first			*/
		unsigned steps		= 0;		/*!< \brief the steps planned, at least \c step					*/
		double fraction		= 0.0;		/*!< \brief how far the step is, 0 to 1							*/
		std::string label;				/*!< \brief what the step does										*/
		std::string detail;				/*!< \brief the step's last line of detail, or empty				*/
		double secondsInStep	= 0.0;	/*!< \brief since the step began									*/
		double secondsInRun		= 0.0;	/*!< \brief since the run started; kept after finish()				*/

		/*!	\brief the step's time left if it goes on as it went: the time so far, scaled
		 * 	\return	seconds; negative while the step has too little behind it to tell (under 2 %, or 5 s)
		 */
		[[nodiscard]] double secondsLeftInStep() const
		{
			constexpr double leastFraction = 0.02;
			constexpr double leastSeconds  = 5.0;
			if(fraction < leastFraction || secondsInStep < leastSeconds)
				return -1.0;
			return secondsInStep * (1.0 - fraction) / fraction;
		}
	};

	hcProgress() = default;									/*!< \brief no run yet: not running, step 0 of 0		*/
	hcProgress(const hcProgress &other) = delete;				/*!< \brief shared by its threads: not copied			*/
	hcProgress &operator=(const hcProgress &other) = delete;	/*!< \brief shared by its threads: not copied			*/

	/*!	\brief a run begins: no step yet, the run's clock started; a stop asked for already still holds
	 * 	\param	plannedSteps	how many steps it expects to begin or skip
	 */
	void start(unsigned plannedSteps)
	{
		const std::scoped_lock lock(mutex);
		state			= Snapshot{};
		state.running	= true;
		state.steps		= plannedSteps;
		runStart		= Clock::now();
		stepStart		= runStart;
	}

	/*!	\brief the next step begins, at 0
	 * 	\param	label	what it does, as the progress bar says it
	 */
	void begin(const std::string &label)
	{
		const std::scoped_lock lock(mutex);
		++state.step;
		state.steps		= std::max(state.steps, state.step);
		state.fraction	= 0.0;
		state.label		= label;
		state.detail.clear();
		stepStart		= Clock::now();
	}

	/*!	\brief a planned step needs no work - its result is there already: counted, the label and the bar left as they are	*/
	void skip()
	{
		const std::scoped_lock lock(mutex);
		++state.step;
		state.steps = std::max(state.steps, state.step);
	}

	/*!	\brief how far the step is
	 * 	\param	fraction	0 to 1, clamped; a smaller one than the step has reached is ignored
	 */
	void set(double fraction)
	{
		const std::scoped_lock lock(mutex);
		state.fraction = std::max(state.fraction, std::clamp(fraction, 0.0, 1.0));
	}

	/*!	\brief how far the step is, with a line about it
	 * 	\param	fraction	as set(double)
	 * 	\param	detail		the line, replacing the last
	 */
	void set(double fraction, const std::string &detail)
	{
		const std::scoped_lock lock(mutex);
		state.fraction	= std::max(state.fraction, std::clamp(fraction, 0.0, 1.0));
		state.detail	= detail;
	}

	/*!	\brief the run ends - done, failed or stopped: not running, the run's time kept	*/
	void finish()
	{
		const std::scoped_lock lock(mutex);
		state.secondsInRun	= seconds(runStart);
		state.running		= false;
	}

	void requestStop() noexcept { stop.store(true); }	/*!< \brief asks the computation to leave off where it next can	*/

	void clearStopRequest() noexcept { stop.store(false); }
		/*!< \brief takes a stop request back: called by whoever starts a computation, before it starts			*/

	/*!	\brief whether the computation has been asked to stop
	 * 	\return	true from requestStop() until clearStopRequest()
	 */
	[[nodiscard]] bool stopRequested() const noexcept { return stop.load(); }

	/*!	\brief the progress now
	 * 	\return	a copy, with the clocks read
	 */
	[[nodiscard]] Snapshot snapshot() const
	{
		const std::scoped_lock lock(mutex);
		Snapshot copy = state;
		if(copy.running)
		{
			copy.secondsInStep	= seconds(stepStart);
			copy.secondsInRun	= seconds(runStart);
		}
		return copy;
	}

private:

	using Clock = std::chrono::steady_clock;

	static double seconds(Clock::time_point since)
	{
		return std::chrono::duration<double>(Clock::now() - since).count();
	}

	mutable std::mutex mutex;			// guards state and the clocks
	Snapshot state;						// secondsInStep is filled by snapshot(); secondsInRun too while running
	Clock::time_point runStart;
	Clock::time_point stepStart;
	std::atomic<bool> stop{false};
};

#endif // HCPROGRESS_H
