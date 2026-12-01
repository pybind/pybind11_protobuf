"""Test pybind11_protobuf with multiple threads.

Run with `blaze test :thread_test --config=tsan`.
"""

import concurrent.futures
import threading

from absl.testing import absltest
from absl.testing import parameterized
from google.protobuf import descriptor_pb2
from google.protobuf import descriptor_pool
from google.protobuf import message_factory

from pybind11_protobuf.tests import thread_module


def make_message(x):
  return thread_module.make_message(x)


def make_message_string_view(x):
  return thread_module.make_message_string_view(x)


def make_message_no_gil(x):
  return thread_module.make_message_no_gil(x)


def make_message_string_view_no_gil(x):
  return thread_module.make_message_string_view_no_gil(x)


class ThreadTest(parameterized.TestCase):

  def test_cold_parallel(self):
    num_threads = 4
    barrier = threading.Barrier(num_threads, timeout=30.0)

    # Race cold return casts before TestMessage / test_pb2 is warmed.
    def cold_return_worker(idx):
      barrier.wait()
      msg = thread_module.make_message(f'v{idx}')
      msg_no_gil = thread_module.make_message_no_gil(f'g{idx}')
      return msg.string_value, msg_no_gil.string_value

    with concurrent.futures.ThreadPoolExecutor(
        max_workers=num_threads
    ) as executor:
      results = list(executor.map(cold_return_worker, range(num_threads)))
    self.assertEqual(
        [(f'v{i}', f'g{i}') for i in range(num_threads)],
        results,
    )

    # Race cold Python DescriptorPool wrapping and DescriptorPoolDatabase loads
    # through proto_caster_load_impl<proto2::Message>.
    dyn_pool = descriptor_pool.DescriptorPool()
    dyn_pool.Add(
        descriptor_pb2.FileDescriptorProto(
            name='pybind11_protobuf/tests/dyn_thread.proto',
            package='pybind11.test',
            message_type=[
                descriptor_pb2.DescriptorProto(
                    name='DynamicInt',
                    field=[
                        descriptor_pb2.FieldDescriptorProto(
                            name='value',
                            number=1,
                            type=descriptor_pb2.FieldDescriptorProto.TYPE_INT32,
                        )
                    ],
                )
            ],
        )
    )
    dyn_cls = message_factory.GetMessageClass(
        dyn_pool.FindMessageTypeByName('pybind11.test.DynamicInt')
    )
    dyn_msgs = [dyn_cls(value=100 + i) for i in range(num_threads)]

    def cold_dynamic_worker(idx):
      barrier.wait()
      return thread_module.read_int_value(dyn_msgs[idx])

    with concurrent.futures.ThreadPoolExecutor(
        max_workers=num_threads
    ) as executor:
      dyn_results = list(executor.map(cold_dynamic_worker, range(num_threads)))
    self.assertEqual([100 + i for i in range(num_threads)], dyn_results)

  @parameterized.named_parameters(
      ('make_message', make_message),
      ('make_message_string_view', make_message_string_view),
      ('make_message_no_gil', make_message_no_gil),
      ('make_message_string_view_no_gil', make_message_string_view_no_gil),
  )
  def test_parallel(self, fn):
    fn('a')

    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as executor:
      results = list(executor.map(fn, ['abc'] * 10))

    for x in results:
      self.assertEqual('abc', x.string_value)


if __name__ == '__main__':
  absltest.main()
